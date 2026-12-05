<!-- Banner eklediğinde aşağıdaki yorum satırını kaldır:
<p align="center"><img src="assets/banner.png" alt="MiniFRC" width="100%"></p>
-->

# MiniFRC

ESP32 tabanlı robot kontrol sistemi ve Python Driver Station uygulaması.

![ESP32](https://img.shields.io/badge/Platform-ESP32-333333) ![Arduino](https://img.shields.io/badge/Arduino-ESP32%20Core%203.x-00979D) ![Python](https://img.shields.io/badge/Python-3-3776AB)

**Robot Kurulum ve Kullanım Kılavuzu** · [API Referans Kılavuzu](API.md)

## İçindekiler

- [Gerekli malzemeler](#1-gerekli-malzemeler)
- [Arduino IDE kurulumu](#2-arduino-ide-kurulumu)
- [ESP32 kart desteği](#3-esp32-kart-desteği)
- [USB sürücüsü](#4-usb-sürücüsünü-kurma)
- [Proje dosyaları](#5-proje-dosyaları)
- [Kod ve ayarlar](#6-kodu-açma-ve-ayarlar)
- [ESP32'ye yükleme](#7-esp32ye-yükleme)
- [WiFi bağlantısı](#8-robotla-bağlantı-wifi)
- [Driver Station](#9-sürüş-uygulaması-driver_stationpy)
- [Hızlı başlangıç](#10-hızlı-başlangıç-özeti)

## 1. Gerekli malzemeler

- ESP32 DevKit (standart, 30 pinli)
- Veri aktarabilen Micro USB kablosu (sadece şarj kablosu çalışmaz)
- Windows / macOS / Linux bilgisayar
- İnternet bağlantısı (ilk kurulum için)

## 2. Arduino IDE kurulumu

1. [Arduino IDE](https://www.arduino.cc/en/software) adresinden işletim sistemine uygun 2.x sürümünü indir.
2. Kurulumu varsayılan ayarlarla tamamla.
3. Arduino IDE'yi aç. Sürücü yükleme izni sorarsa onayla.

## 3. ESP32 kart desteği

1. **File → Preferences** menüsünü aç (macOS: Arduino IDE → Settings).
2. **Additional boards manager URLs** alanına aşağıdaki adresi ekle. Başka adres varsa virgülle ayır.

   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

3. **OK** ile kaydet.
4. **Boards Manager** bölümünde `esp32` ara.
5. **esp32 by Espressif Systems** paketinin 3.0.0 veya üzeri sürümünü kur.

## 4. USB sürücüsünü kurma

Kart üzerindeki USB çipine göre sürücü gerekebilir.

| Çip | Sürücü |
| --- | --- |
| CP2102 / CP210x | Silicon Labs CP210x USB to UART Bridge VCP Driver |
| CH340 / CH341 | WCH CH341SER |

Windows'ta Aygıt Yöneticisi → Bağlantı Noktaları (COM ve LPT), macOS/Linux'ta Arduino IDE → Tools → Port bölümünü kontrol et. Port görünmüyorsa önce kabloyu, ardından sürücüyü kontrol et.

## 5. Proje dosyaları

```text
mini-frc/
├── README.md
├── API.md
├── driver_station.py
└── Robot/
    ├── Robot.ino
    ├── MiniFRC_Core.cpp
    └── MiniFRC_Core.h
```

`Robot/` klasörü ESP32 kodlarını, `driver_station.py` ise bilgisayarda çalışan sürüş uygulamasını içerir.

> [!IMPORTANT]
> Robot klasörü ve Robot.ino aynı adı taşımalıdır. Core dosyalarını aynı klasörde tut.

## 6. Kodu açma ve ayarlar

### 6.1 Projeyi açma

Arduino IDE'de **File → Open** ile `Robot/Robot.ino` dosyasını aç. Core dosyaları ayrı sekmelerde görünür.

### 6.2 Kodda değiştirilecek yerler

**Takım statik IP adresi**

```cpp
IPAddress takimIP(192, 168, 1, 101);
```

Örnek adres yerine organizasyonun takımına verdiği IP adresini, noktalar yerine virgül kullanarak yaz. Field ağında Driver Station üzerindeki Robot IP alanına da aynı adresi gir.

**Takımın test WiFi adı**

```cpp
robot.begin("MiniFRC_Takim_9595", takimIP);
```

`9595` yerine kendi takım numaranı yaz. Robot ilk 5 saniye Field ağına bağlanmayı dener; bağlanamazsa kendi test ağını açar. Test IP adresi `192.168.4.1` olarak kalır.

**Pin ayarları ve robot kodu**

`PinConfig pinler` bloğunu mentorunla kontrol et. Standart donanımda varsayılan ayarları koru. `robot.update()` ve `delay(2)` satırlarını silme. Core dosyalarını değiştirme. Fonksiyonlar için [API referansına](API.md) bak.

### 6.3 Kart ayarları

| Tools ayarı | Değer |
| --- | --- |
| Board | ESP32 Dev Module |
| Port | ESP32'nin bağlı olduğu port (örn. COM3) |
| Upload Speed | 921600 veya sorun olursa 115200 |

Diğer ayarları varsayılan bırak.

## 7. ESP32'ye yükleme

1. Verify ile derlemeyi kontrol et.
2. Upload düğmesine bas.
3. Auto-reset özelliği yoksa Connecting mesajında BOOT düğmesini yükleme başlayana kadar basılı tut.
4. Done uploading mesajını bekle. Gerekirse EN (RESET) düğmesine bas.

| Sorun | Çözüm |
| --- | --- |
| Port görünmüyor | Kabloyu, sürücüyü ve USB portunu kontrol et. |
| Failed to connect to ESP32 | BOOT düğmesini kontrol et. |
| Permission denied (Linux) | `sudo usermod -a -G dialout $USER` komutundan sonra oturumu kapatıp aç. |
| Core.h bulunamadı | Üç robot kaynak dosyasının aynı klasörde olduğunu kontrol et. |
| Yükleme sırasında kopma | Upload Speed değerini 115200 yap. |
| Port meşgul | Seri Monitör veya portu kullanan diğer programı kapat. |

## 8. Robotla bağlantı (WiFi)

| | Mod A — Test (AP) | Mod B — Field (STA) |
| --- | --- | --- |
| Ağ | Robotun kendi WiFi ağı | Yarışma saha ağı |
| Robot IP | `192.168.4.1` | Organizasyonun verdiği statik IP |
| Kullanım | Atölye / test | Yarışma |

ESP32 yalnızca 2.4 GHz WiFi ağlarını destekler. Bağlantı modu başlangıçta otomatik seçilir.

### 8.1 Test ağı

Robotun oluşturduğu takım ağına bağlan. Varsayılan ağ adı `MiniFRC_Takim_9595`, varsayılan parola `12345678` şeklindedir. İnternet yok uyarısı normaldir.

### 8.2 Field ağı

Robot ve bilgisayar aynı saha ağında bulunmalıdır. Takımına verilen IP adresini kullan; başka bir takımın IP adresini kullanma.

## 9. Sürüş uygulaması: driver_station.py

### 9.1 Python kurulumu

[Python 3](https://www.python.org/downloads/) indir. Windows kurulumunda Add Python to PATH seçeneğini işaretle.

```bash
python --version
```

### 9.2 Gerekli kütüphaneler

Klavye için ek Python paketi gerekmez (Tkinter mevcut olmalıdır). Gamepad desteği için Pygame gereklidir.

### 9.3 IP ayarları

Python kodunu düzenlemek gerekmez. Driver Station üzerindeki **Robot IP** kutusunu kullan. Test için `192.168.4.1`, Field için `takimIP` ile aynı adres geçerlidir. IP adresini yalnızca robot devre dışıyken değiştir.

### 9.4 Uygulamayı çalıştırma

Terminalde `driver_station.py` dosyasının bulunduğu klasöre geç:

```bash
python driver_station.py
```

Bağlantı moduna uygun IP adresini gir. **BAĞLI (UDP)** göstergesi telemetri alındığını belirtir; motorların etkin olduğunu doğrulamaz.

### 9.5 Robotu sürme

Kontroller mentor gözetiminde güvenli ve boş bir test alanında doğrulanmalıdır.

| Arayüz | İşlev |
| --- | --- |
| TeleOperated | Sürücü kontrolü modu |
| Autonomous | Robot.ino içindeki otonom kod modu |
| ENABLE | Seçili modu etkinleştirme komutu |
| DISABLE | Robotu devre dışı bırakma komutu |
| E-STOP (SPACE) | Yazılımsal acil durdurma |
| E-STOP SIFIRLA | Yalnızca uygulamanın kendi E-STOP kilidini temizler |

Mod değişikliği uygulamayı devre dışı bırakır. Örnek Robot.ino klavye eşleşmeleri W/S (ileri/geri), A/D (dönüş), Q/E (ön silindir), R/F (üst silindir) şeklindedir. Gamepad eşleşmeleri sol ve sağ çubuklar ile A/B ve X/Y düğmeleridir; kontrolcüye göre değişebilir.

Canlı telemetri dört enkoderin tik sayısını, alt bölüm ise joystick eksenlerini ve tuş maskesini gösterir.

> [!WARNING]
> Watchdog, 500 ms boyunca paket gelmediğinde motorları durdurmayı amaçlar. Bağlantı geri geldiğinde otomatik yeniden etkinleşme mümkündür. E-STOP kilidi ESP32 yeniden başlatılana kadar kalır. Yazılımsal E-STOP fiziksel güvenlik önlemlerinin yerine geçmez. Donanım üzerinde doğrulama yapılmamıştır.

### 9.6 Bağlantı sorunları

| Sorun | Kontrol |
| --- | --- |
| Robot ağı görünmüyor | Güç ve firmware durumunu kontrol et. |
| Uygulama bağlanmıyor | IP adresini ve WiFi ağını kontrol et. |
| Windows güvenlik duvarı | Python ağ erişim izinlerini kontrol et. |
| Bağlantı sık kopuyor | Ağ sinyalini ve güç durumunu kontrol et. |
| İnternet yok | Test ağı internet sağlamaz. |

## 10. Hızlı başlangıç özeti

Arduino IDE ve ESP32 kart desteğini kur → Robot.ino dosyasını aç → Takım ayarlarını düzenle → Kart ve portu seç → Firmware'i yükle → Python ve Driver Station bağlantısını hazırla.

Programlama fonksiyonlarının tamamı için [MiniFRC API Referans Kılavuzu](API.md).
