#include "MiniFRC_Core.h"

static volatile long _encSolOn   = 0;
static volatile long _encSolArka = 0;
static volatile long _encSagOn   = 0;
static volatile long _encSagArka = 0;

static void IRAM_ATTR isrSolOn()   { _encSolOn++; }
static void IRAM_ATTR isrSolArka() { _encSolArka++; }
static void IRAM_ATTR isrSagOn()   { _encSagOn++; }
static void IRAM_ATTR isrSagArka() { _encSagArka++; }

static float clampf(float v) {
    if (v > 1.0f) return 1.0f;
    if (v < -1.0f) return -1.0f;
    return v;
}

void MiniFRC::setPins(const PinConfig& pins) {
    _pins = pins;
}

void MiniFRC::_initOutPin(int p) {
    if (p >= 0) {
        pinMode(p, OUTPUT);
        digitalWrite(p, LOW);
    }
}

void MiniFRC::_writeDigital(int p, uint8_t val) {
    if (p >= 0) digitalWrite(p, val);
}

void MiniFRC::_writePWM(int p, int val) {
    if (p >= 0) analogWrite(p, val);
}

void MiniFRC::_stopChannel(int pinIn1, int pinIn2, int pinPwmA, int pinPwmB) {
    if (pinPwmA < 0 && pinPwmB < 0) {
        // DRV8833 modu
        _writePWM(pinIn1, 0);
        _writePWM(pinIn2, 0);
    } else {
        // L298N / TB6612FNG modu
        _writeDigital(pinIn1, LOW);
        _writeDigital(pinIn2, LOW);
        _writePWM(pinPwmA, 0);
        _writePWM(pinPwmB, 0);
    }
}

void MiniFRC::begin(const char* teamAP_SSID, IPAddress staticIP, const char* fieldSSID, const char* fieldPass, const char* apPass) {
    _initOutPin(_pins.solOnPWM);   _initOutPin(_pins.solArkaPWM);
    _initOutPin(_pins.solIn1);     _initOutPin(_pins.solIn2);
    _initOutPin(_pins.sagOnPWM);   _initOutPin(_pins.sagArkaPWM);
    _initOutPin(_pins.sagIn1);     _initOutPin(_pins.sagIn2);
    _initOutPin(_pins.mek1PWM);    _initOutPin(_pins.mek1In1);    _initOutPin(_pins.mek1In2);
    _initOutPin(_pins.mek2PWM);    _initOutPin(_pins.mek2In1);    _initOutPin(_pins.mek2In2);
    stopAllMotors();

    if (_pins.enkSolOn >= 0) {
        pinMode(_pins.enkSolOn, INPUT);
        attachInterrupt(digitalPinToInterrupt(_pins.enkSolOn), isrSolOn, RISING);
    }
    if (_pins.enkSolArka >= 0) {
        pinMode(_pins.enkSolArka, INPUT);
        attachInterrupt(digitalPinToInterrupt(_pins.enkSolArka), isrSolArka, RISING);
    }
    if (_pins.enkSagOn >= 0) {
        pinMode(_pins.enkSagOn, INPUT);
        attachInterrupt(digitalPinToInterrupt(_pins.enkSagOn), isrSagOn, RISING);
    }
    if (_pins.enkSagArka >= 0) {
        pinMode(_pins.enkSagArka, INPUT);
        attachInterrupt(digitalPinToInterrupt(_pins.enkSagArka), isrSagArka, RISING);
    }

    // 1. AŞAMA: İlk 5 saniye Saha Ağına (MiniFRC_Field) Statik IP ile bağlanmayı dene
    IPAddress gateway(192, 168, 1, 1);
    IPAddress subnet(255, 255, 255, 0);

    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.config(staticIP, gateway, subnet);
    WiFi.begin(fieldSSID, fieldPass);

    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - startAttempt) < FIELD_SEARCH_MS) {
        delay(100);
    }

    // 2. AŞAMA: Saha ağı bulunamazsa otomatik Test Moduna (AP - 192.168.4.1) geç
    if (WiFi.status() != WL_CONNECTED) {
        WiFi.disconnect(true);
        delay(100);
        WiFi.mode(WIFI_AP);
        WiFi.softAP(teamAP_SSID, apPass);
    }

    WiFi.setSleep(false);
    _udp.begin(MINIFRC_UDP_PORT);
}

void MiniFRC::update() {
    for (int i = 0; i < 8; i++) {
        if (_udp.parsePacket() <= 0) break;

        char buf[96];
        int len = _udp.read(buf, sizeof(buf) - 1);
        if (len <= 0) continue;
        buf[len] = '\0';

        int modeVal = 0;
        unsigned int btns = 0;
        float lx = 0, ly = 0, rx = 0, ry = 0;

        if (sscanf(buf, "%d,%f,%f,%f,%f,%u", &modeVal, &lx, &ly, &rx, &ry, &btns) != 6) continue;

        if (modeVal == MODE_ESTOP) {
            _eStopped = true;
        }
        if (modeVal == MODE_DISABLED) {
            _needDisableFirst = false;
        }

        if (_eStopped) {
            _currentMode = MODE_ESTOP;
            stopAllMotors();
        } else if (_needDisableFirst) {
            _currentMode = MODE_DISABLED;
        } else {
            _currentMode = (modeVal == 1) ? MODE_TELEOP : (modeVal == 2 ? MODE_AUTO : MODE_DISABLED);
        }

        _gp.leftX = clampf(lx);
        _gp.leftY = clampf(ly);
        _gp.rightX = clampf(rx);
        _gp.rightY = clampf(ry);
        _gp.buttons = (uint16_t)btns;

        _dsIP = _udp.remoteIP();
        _dsPort = _udp.remotePort();
        _hasDS = true;
        _lastPacketTime = millis();
    }

    // WATCHDOG
    if (millis() - _lastPacketTime > WATCHDOG_MS) {
        if (!_eStopped) {
            _currentMode = MODE_DISABLED;
        }
        _gp = GamepadData();
        stopAllMotors();
    }

    // Robot devre disiyken tum motorlari durdur
    if (!isEnabled()) {
        stopAllMotors();
    }

    if (_hasDS && (millis() - _lastTelTime >= 100)) {
        _sendTelemetry();
        _lastTelTime = millis();
    }

    if (_hasDS && (millis() - _lastTelTime >= 100)) {
        _sendTelemetry();
        _lastTelTime = millis();
    }
}

void MiniFRC::_sendTelemetry() {
    char msg[128];
    snprintf(msg, sizeof(msg), "TEL,%ld,%ld,%ld,%ld,%lu,%d\n",
             _encSolOn, _encSolArka, _encSagOn, _encSagArka, millis(), _eStopped ? 1 : 0);
    _udp.beginPacket(_dsIP, _dsPort);
    _udp.print(msg);
    _udp.endPacket();
}

void MiniFRC::_setSingleMotor(int pinIn1, int pinIn2, int pinPwm, float speed) {
    if (!isEnabled()) {
        _stopChannel(pinIn1, pinIn2, pinPwm);
        return;
    }

    speed = clampf(speed);
    int pwmVal = (int)(fabsf(speed) * 255.0f);

    if (pinPwm < 0) {
        // DRV8833 MODU (PWM doğrudan IN1/IN2 pinlerine verilir)
        if (speed > 0.02f) {
            _writePWM(pinIn1, pwmVal);
            _writePWM(pinIn2, 0);
        } else if (speed < -0.02f) {
            _writePWM(pinIn1, 0);
            _writePWM(pinIn2, pwmVal);
        } else {
            _writePWM(pinIn1, 0);
            _writePWM(pinIn2, 0);
        }
    } else {
        // L298N ve TB6612FNG MODU
        if (speed > 0.02f) {
            _writeDigital(pinIn1, HIGH);
            _writeDigital(pinIn2, LOW);
        } else if (speed < -0.02f) {
            _writeDigital(pinIn1, LOW);
            _writeDigital(pinIn2, HIGH);
        } else {
            _writeDigital(pinIn1, LOW);
            _writeDigital(pinIn2, LOW);
        }
        _writePWM(pinPwm, pwmVal);
    }
}

void MiniFRC::_setSideDrive(int pinIn1, int pinIn2, int pinPwmA, int pinPwmB, float spdA, float spdB) {
    // PWM pinleri -1 ise DRV8833 modudur (Tek kanaldan paralel sürüş)
    if (pinPwmA < 0 && pinPwmB < 0) {
        _setSingleMotor(pinIn1, pinIn2, -1, spdA);
        return;
    }

    if (!isEnabled()) {
        _stopChannel(pinIn1, pinIn2, pinPwmA, pinPwmB);
        return;
    }

    spdA = clampf(spdA);
    spdB = clampf(spdB);

    float dirRef = (fabsf(spdA) >= fabsf(spdB)) ? spdA : spdB;
    int dir = 0;
    if (dirRef > 0.02f)       dir = 1;
    else if (dirRef < -0.02f) dir = -1;

    if (dir > 0)      { _writeDigital(pinIn1, HIGH); _writeDigital(pinIn2, LOW);  }
    else if (dir < 0) { _writeDigital(pinIn1, LOW);  _writeDigital(pinIn2, HIGH); }
    else              { _writeDigital(pinIn1, LOW);  _writeDigital(pinIn2, LOW);  }

    // Ortak yöne uymayan (zıt işaretli) motor durdurulur
    int pwmA = (dir * spdA > 0.02f) ? (int)(fabsf(spdA) * 255.0f) : 0;
    int pwmB = (dir * spdB > 0.02f) ? (int)(fabsf(spdB) * 255.0f) : 0;
    _writePWM(pinPwmA, pwmA);
    _writePWM(pinPwmB, pwmB);
}

void MiniFRC::setDriveMotors(float solOn, float solArka, float sagOn, float sagArka) {
    _setSideDrive(_pins.solIn1, _pins.solIn2, _pins.solOnPWM, _pins.solArkaPWM, solOn, solArka);
    _setSideDrive(_pins.sagIn1, _pins.sagIn2, _pins.sagOnPWM, _pins.sagArkaPWM, sagOn, sagArka);
}

void MiniFRC::tankDrive(float leftSpeed, float rightSpeed) {
    setDriveMotors(leftSpeed, leftSpeed, rightSpeed, rightSpeed);
}

void MiniFRC::arcadeDrive(float forward, float turn) {
    float left  = clampf(forward + turn);
    float right = clampf(forward - turn);
    tankDrive(left, right);
}

void MiniFRC::setIntakeMotor(float speed) {
    _setSingleMotor(_pins.mek1In1, _pins.mek1In2, _pins.mek1PWM, speed);
}

void MiniFRC::setIndexerMotor(float speed) {
    _setSingleMotor(_pins.mek2In1, _pins.mek2In2, _pins.mek2PWM, speed);
}

void MiniFRC::stopAllMotors() {
    _stopChannel(_pins.solIn1, _pins.solIn2, _pins.solOnPWM, _pins.solArkaPWM);
    _stopChannel(_pins.sagIn1, _pins.sagIn2, _pins.sagOnPWM, _pins.sagArkaPWM);
    _stopChannel(_pins.mek1In1, _pins.mek1In2, _pins.mek1PWM);
    _stopChannel(_pins.mek2In1, _pins.mek2In2, _pins.mek2PWM);
}

long MiniFRC::getEncoderSolOn() const   { return _encSolOn; }
long MiniFRC::getEncoderSolArka() const { return _encSolArka; }
long MiniFRC::getEncoderSagOn() const   { return _encSagOn; }
long MiniFRC::getEncoderSagArka() const { return _encSagArka; }

void MiniFRC::resetEncoders() {
    noInterrupts();
    _encSolOn = _encSolArka = _encSagOn = _encSagArka = 0;
    interrupts();
}
