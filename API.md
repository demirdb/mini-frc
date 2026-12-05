# MiniFRC API Referans Kılavuzu

`Robot.ino` için programlama başvuru kaynağı · `MiniFRC_Core.h` / `MiniFRC_Core.cpp`

[← Kurulum ve kullanım kılavuzu](README.md)

Bu belge public API'yi açıklar. Donanım üzerinde doğrulama yapılmamıştır. Motorlu sistemleri mentor gözetiminde ve güvenli test alanında değerlendirin.

## İçindekiler

- [Başlatma ve haberleşme](#1-başlatma-ve-haberleşme)
- [Robot durumu](#2-robot-durumu)
- [Sürüş ve mekanizma fonksiyonları](#3-sürüş-ve-mekanizma-fonksiyonları)
- [Enkoder fonksiyonları](#4-enkoder-fonksiyonları)
- [GamepadData](#5-gamepaddata)
- [Güvenlik ve uygulama sınırları](#6-güvenlik-ve-uygulama-sınırları)

## 1. Başlatma ve haberleşme

### `setPins()`

```cpp
void setPins(const PinConfig& pins);
```

`pins`: GPIO yapılandırması. `begin()` öncesinde çağrılır. Kullanılmayan pinler `-1` olabilir. Dönüş değeri yoktur.

### `begin()`

```cpp
void begin(const char* teamAP_SSID, IPAddress staticIP,
           const char* fieldSSID, const char* fieldPass,
           const char* apPass);
```

Donanımı ve UDP bağlantısını başlatır. Son üç parametre isteğe bağlıdır.

| Parametre | Açıklama |
| --- | --- |
| `teamAP_SSID` | Test ağı adı |
| `staticIP` | Organizasyonun verdiği saha IP'si |
| `fieldSSID` | Saha ağı adı (varsayılan `MiniFRC_Field`) |
| `fieldPass` | Saha ağı parolası |
| `apPass` | Test ağı parolası |

Parolaların varsayılan değerleri header dosyasında tanımlıdır. Dönüş değeri yoktur.

### `update()`

```cpp
void update();
```

UDP paketlerini, 500 ms watchdog kontrolünü, E-STOP ve telemetriyi işler. `loop()` içinde düzenli çağrılmalıdır. Parametre ve dönüş değeri yoktur.

## 2. Robot durumu

Aşağıdaki fonksiyonlar parametre almaz.

| Fonksiyon | Dönüş değeri / açıklama |
| --- | --- |
| `RobotMode getMode() const` | Geçerli robot modu |
| `bool isEnabled() const` | TELEOP veya AUTO etkinse ve E-STOP yoksa `true` |
| `bool isTeleop() const` | TELEOP etkinse `true` |
| `bool isAutonomous() const` | AUTO etkinse `true` |
| `bool isEStopped() const` | E-STOP kilidi varsa `true` |
| `const GamepadData& getGamepad() const` | Son alınan kontrolcü verisine salt okunur referans |

### RobotMode

| Sabit | Değer |
| --- | ---: |
| `MODE_DISABLED` | 0 |
| `MODE_TELEOP` | 1 |
| `MODE_AUTO` | 2 |
| `MODE_ESTOP` | 3 |

## 3. Sürüş ve mekanizma fonksiyonları

Hız parametreleri `-1.0` ile `+1.0` arasındadır; `0` durma komutudur. İşaret yönü, mutlak değer PWM oranını belirtir. Gerçek yön kablolamaya bağlıdır. Dönüş değerleri yoktur.

| Fonksiyon | Parametreler ve işlev |
| --- | --- |
| `void arcadeDrive(float forward, float turn)` | `forward`: ileri/geri; `turn`: dönüş. Sol ve sağ değerler toplam ve fark ile hesaplanıp ayrı ayrı sınırlandırılır. |
| `void tankDrive(float leftSpeed, float rightSpeed)` | Sol ve sağ taraf hız komutları. |
| `void setDriveMotors(float solOn, float solArka, float sagOn, float sagArka)` | Sırasıyla sol ön, sol arka, sağ ön, sağ arka hız komutları. |
| `void setIntakeMotor(float speed)` | M5 / ön mekanizma hız komutu. |
| `void setIndexerMotor(float speed)` | M6 / üst mekanizma hız komutu. |
| `void stopAllMotors()` | Parametre almaz. Tüm motor çıkışlarını durdurur; robot modunu değiştirmez. |

> [!NOTE]
> Aynı tarafta ortak yön kullanılır; zıt yön isteyen motor durdurulur. DRV8833 modunda yalnızca ön motor komutu kullanılır.

## 4. Enkoder fonksiyonları

| Fonksiyon | Açıklama |
| --- | --- |
| `long getEncoderSolOn() const` | Sol ön enkoderin yükselen kenar sayısı |
| `long getEncoderSolArka() const` | Sol arka enkoderin yükselen kenar sayısı |
| `long getEncoderSagOn() const` | Sağ ön enkoderin yükselen kenar sayısı |
| `long getEncoderSagArka() const` | Sağ arka enkoderin yükselen kenar sayısı |
| `void resetEncoders()` | Dört sayacı sıfırlar; dönüş değeri yoktur. |

Tüm enkoder fonksiyonları parametresizdir. Enkoderler yön algılamaz. Tik sayısı doğrudan mesafe veya hız değildir.

## 5. GamepadData

| Alan | Tür | Açıklama |
| --- | --- | --- |
| `leftX`, `leftY` | `float` | Sol çubuk eksenleri, -1.0 ile +1.0 |
| `rightX`, `rightY` | `float` | Sağ çubuk eksenleri, -1.0 ile +1.0 |
| `buttons` | `uint16_t` | Düğme bit maskesi |

| Fonksiyon | Açıklama | Klavye |
| --- | --- | --- |
| `bool getButton(uint8_t idx) const` | 0–15 arası bit indeksi; ilgili bit etkinse `true` | — |
| `bool getA() const` | 0. bitin durumu | Q |
| `bool getB() const` | 1. bitin durumu | E |
| `bool getX() const` | 2. bitin durumu | R |
| `bool getY() const` | 3. bitin durumu | F |

`getA()`, `getB()`, `getX()` ve `getY()` parametre almaz. Driver Station gamepad için en fazla ilk 8 biti gönderir.

## 6. Güvenlik ve uygulama sınırları

> [!WARNING]
> E-STOP yazılımsal olarak kilitlenir ve ESP32 yeniden başlatılana kadar devam eder. Watchdog bağlantı kaybında motorları durdurur; bağlantı geri geldiğinde yeniden etkinleşme mümkündür. UDP gönderen doğrulaması yoktur. Yazılımsal E-STOP fiziksel güç kesme sisteminin yerine geçmez.

---

[Kurulum ve kullanım kılavuzuna dön](README.md)
