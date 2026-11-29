#include "MiniFRC_Core.h"

MiniFRC robot;
RobotMode oncekiMod = MODE_DISABLED;

// 1. TAKIM STATİK IP ADRESİ (Organizasyonun verdiği IP)
// Saha ağında Driver Station'daki "Robot IP" kutusuna da bu adresi yazın.
IPAddress takimIP(192, 168, 1, 101);

void setup() {
    Serial.begin(115200);

    // 2. PİN AYARLARI (Kendi kablolamanıza göre değiştirebilirsiniz)
    // Kullanmadığınız motor/enkoder veya DRV8833 PWM pinleri için -1 yazın.
    // UYARI: L298N üzerindeki ENA/ENB jumper'larını sökün (GPIO 12 boot pinidir).
    PinConfig pinler;
    pinler.solOnPWM   = 12;
    pinler.solArkaPWM = 14;
    pinler.solIn1     = 27;
    pinler.solIn2     = 26;

    pinler.sagOnPWM   = 13;
    pinler.sagArkaPWM = 32;
    pinler.sagIn1     = 25;
    pinler.sagIn2     = 33;

    pinler.mek1PWM    = 5;
    pinler.mek1In1    = 18;
    pinler.mek1In2    = 19;

    pinler.mek2PWM    = 23;
    pinler.mek2In1    = 21;
    pinler.mek2In2    = 22;

    pinler.enkSolOn   = 35;
    pinler.enkSolArka = 34;
    pinler.enkSagOn   = 39;
    pinler.enkSagArka = 36;

    robot.setPins(pinler);

    // 3. ROBOTU BAŞLAT (İlk 5 sn MiniFRC_Field arar, bulamazsa AP açar)
    robot.begin("MiniFRC_Takim_9595", takimIP);
}

void loop() {
    robot.update(); // Haberleşme, Watchdog ve E-Stop kontrolü (SİLMEYİN)

    RobotMode mod = robot.getMode();

    // Mod geçişinde bir kez çalışan blok
    if (mod != oncekiMod) {
        if (mod == MODE_AUTO) {
            robot.resetEncoders();
        } else if (mod == MODE_DISABLED || mod == MODE_ESTOP) {
            robot.stopAllMotors();
        }
        oncekiMod = mod;
    }

    // --- TELEOP (SÜRÜCÜ KONTROLÜ) ---
    if (mod == MODE_TELEOP) {
        const GamepadData& gp = robot.getGamepad();

        // Arcade Sürüş (W/S ileri-geri, D sağa / A sola dönüş)
        robot.arcadeDrive(gp.leftY, gp.rightX);

        // 1. Mekanizma (Ön Silindir): A (Q) İleri, B (E) Geri
        if (gp.getA())      robot.setIntakeMotor(0.90f);
        else if (gp.getB()) robot.setIntakeMotor(-0.90f);
        else                robot.setIntakeMotor(0.0f);

        // 2. Mekanizma (Üst Silindir): X (R) İleri, Y (F) Geri
        if (gp.getX())      robot.setIndexerMotor(0.85f);
        else if (gp.getY()) robot.setIndexerMotor(-0.85f);
        else                robot.setIndexerMotor(0.0f);
    }

    // --- AUTONOMOUS (OTONOM) ---
    else if (mod == MODE_AUTO) {
        // NOT: Enkoder yön bilmez, geri giderken de tik artar.
        long ortTik = (robot.getEncoderSolOn() + robot.getEncoderSagOn()) / 2;
        if (ortTik < 40) {
            robot.tankDrive(0.60f, 0.60f);
        } else {
            robot.stopAllMotors();
        }
    }

    delay(2); // Wi-Fi görevlerine zaman tanı (SİLMEYİN)
}