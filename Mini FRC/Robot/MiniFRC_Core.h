#ifndef MINIFRC_CORE_H
#define MINIFRC_CORE_H

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>

// analogWrite() ESP32 Arduino Core 3.0.0 ve üstünde vardır
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR < 3)
#error "Bu kutuphane icin Boards Manager'dan 'esp32 by Espressif Systems' 3.0.0 veya ustu surumu yukleyin."
#endif

#define MINIFRC_UDP_PORT  4210
#define WATCHDOG_MS       500   // 0.5 sn paket gelmezse motorları kes
#define FIELD_SEARCH_MS   5000  // İlk 5 sn saha ağı (MiniFRC_Field) arama süresi

// Takımların kendi pinlerini tanımlayabileceği esnek yapı
// (Varsayılan değerler resmi MiniRIO 3x L298N haritasıdır; kullanılmayan pinlere -1 yazılabilir.
//  DRV8833 kullanan takımlar PWM pinlerine -1 yazarak IN1/IN2 üzerinden PWM sürebilir.)
struct PinConfig {
    // 1. L298N (Sol Sürüş - M1 & M2)
    int solOnPWM   = 12;
    int solArkaPWM = 14;
    int solIn1     = 27;
    int solIn2     = 26;

    // 2. L298N (Sağ Sürüş - M3 & M4)
    int sagOnPWM   = 13;
    int sagArkaPWM = 32;
    int sagIn1     = 25;
    int sagIn2     = 33;

    // 3. L298N (Mekanizmalar - M5 & M6)
    int mek1PWM    = 5;
    int mek1In1    = 18;
    int mek1In2    = 19;

    int mek2PWM    = 23;
    int mek2In1    = 21;
    int mek2In2    = 22;

    // 4x LM393 Optik Enkoder (sadece yükselen kenar sayar, YÖN BİLMEZ)
    int enkSolOn   = 35;
    int enkSolArka = 34;
    int enkSagOn   = 39;
    int enkSagArka = 36;
};

enum RobotMode {
    MODE_DISABLED = 0,
    MODE_TELEOP   = 1,
    MODE_AUTO     = 2,
    MODE_ESTOP    = 3   // Yeniden başlatılana kadar kalıcı kilit (Latch)
};

struct GamepadData {
    float leftX  = 0.0f;
    float leftY  = 0.0f;
    float rightX = 0.0f;
    float rightY = 0.0f;
    uint16_t buttons = 0;

    bool getButton(uint8_t idx) const { return (buttons & (1 << idx)) != 0; }
    bool getA() const { return getButton(0); } // Klavye: Q
    bool getB() const { return getButton(1); } // Klavye: E
    bool getX() const { return getButton(2); } // Klavye: R
    bool getY() const { return getButton(3); } // Klavye: F
};

class MiniFRC {
public:
    void setPins(const PinConfig& pins);

    void begin(const char* teamAP_SSID,
               IPAddress staticIP,
               const char* fieldSSID = "MiniFRC_Field",
               const char* fieldPass = "minifrc2026",
               const char* apPass    = "12345678");
    void update();

    RobotMode getMode() const { return _currentMode; }
    bool isEnabled() const { return !_eStopped && (_currentMode == MODE_TELEOP || _currentMode == MODE_AUTO); }
    bool isTeleop() const { return !_eStopped && _currentMode == MODE_TELEOP; }
    bool isAutonomous() const { return !_eStopped && _currentMode == MODE_AUTO; }
    bool isEStopped() const { return _eStopped; }
    const GamepadData& getGamepad() const { return _gp; }

    void arcadeDrive(float forward, float turn);
    void tankDrive(float leftSpeed, float rightSpeed);
    void setDriveMotors(float solOn, float solArka, float sagOn, float sagArka);

    void setIntakeMotor(float speed);   // M5
    void setIndexerMotor(float speed);  // M6
    void stopAllMotors();

    long getEncoderSolOn() const;
    long getEncoderSolArka() const;
    long getEncoderSagOn() const;
    long getEncoderSagArka() const;
    void resetEncoders();

private:
    PinConfig _pins;
    WiFiUDP _udp;
    IPAddress _dsIP;
    uint16_t _dsPort = 0;
    bool _hasDS = false;

    RobotMode _currentMode = MODE_DISABLED;
    bool _eStopped = false;
    bool _needDisableFirst = true;
    GamepadData _gp;
    unsigned long _lastPacketTime = 0;
    unsigned long _lastTelTime = 0;

    void _initOutPin(int p);
    void _writeDigital(int p, uint8_t val);
    void _writePWM(int p, int val);
    void _stopChannel(int pinIn1, int pinIn2, int pinPwmA, int pinPwmB = -1);
    void _setSideDrive(int pinIn1, int pinIn2, int pinPwmA, int pinPwmB, float spdA, float spdB);
    void _setSingleMotor(int pinIn1, int pinIn2, int pinPwm, float speed);
    void _sendTelemetry();
};

#endif