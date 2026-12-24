# OBC / COM Yazılım Geliştirme — 4. Hafta Uygulama ve Teknik Raporu

**Hazırlayan:** Ayşe — OBC / COM Yazılım Geliştirici  
**Kapsanan Görev:** 4. Hafta — Gerçek OBC Yazılımına Katkı: Sensör Okuma ve Kablosuz LoRa Haberleşme Sistemi (`GÖREVLERİM.pdf`)  
**Rapor Tarihi:** 24 Aralık 2026  
**Hedef Donanım:** 2 × STM32F103C8T6 Blue Pill (ARM Cortex-M3, 128 KB Flash, 8 MHz HSE Kristal)  
**RF Modülleri:** 2 × Ashining `AS32-TTL-100` (SX1278, `433 MHz`, `100 mW`, `9600 bps`, Şeffaf Mod `MD0=0 / MD1=0`)  
**Sensörler:** BMP280 (`HW-611`, SPI1 — Chip ID `0x58`) & MPU-6050 / MPU-6500 (`GY-521`, I2C1 — `WHO_AM_I = 0x70`)  
**Programlayıcılar & Seri Dönüştürücü:** 2 × ST-Link V2 (`SN: 07290A1C8118303030303032`, `SN: 262C16089318303030303032`) & Motorobit CP2102 USB-TTL (`COM8`, `115200 bps`)  
**Telemetri Protokolü:** OTUSAT 39-Bayt Binary Telemetry Protocol (`binary_telemetry_protocol`, `Sync = 0xABCD`, `CRC-16-CCITT`)  
**GitHub Deposu:** [https://github.com/AYceren11/OTUSAT-Ayse](https://github.com/AYceren11/OTUSAT-Ayse)  
**4. Hafta Klasörü (GitHub):** [OTUSAT-Ayse / otusat yeni görevler / 4. Hafta](https://github.com/AYceren11/OTUSAT-Ayse/tree/main/otusat%20yeni%20g%C3%B6revler/4.%20Hafta)

---

## 1. Özet

Bu çalışmada 4 haftalık OBC / COM yol haritasının tüm kazanımları (GPIO & 72 MHz Saat, UART & Donanım Kesmesi, SPI & I2C Sensör Haberleşmesi) birleştirilerek **iki bağımsız STM32F103C8T6 Blue Pill arasında hiçbir fiziksel bağlantı kablosu olmadan %100 kablosuz 433 MHz LoRa uçuş bilgisayarı (OBC) → Yer İstasyonu (GS) haberleşme sistemi** geliştirilmiş ve canlı olarak doğrulanmıştır:

1. **Kart 1 — Uydu Uçuş Bilgisayarı (`Hafta4_OBC_LoRa_TX`):**
   * `SPI1` üzerinden **BMP280** (`0x58`) sıcaklık ve basınç verilerini, `I2C1` üzerinden **MPU-6050 / MPU-6500** (`0x70`) 3 eksen ivmeölçer ve jiroskop verilerini okur; trigonometrik yönelim hesabı (`atan2f`, `sqrtf`) ve jiroskop entegrasyonuyla gerçek zamanlı **Roll, Pitch, Yaw** açılarını üretir.
   * Tüm sensör verilerini ve sistem durumunu (`NOMINAL` / `SAFE`, `ADCS:ON` / `OFF`) depodaki gerçek **`binary_telemetry_protocol` (`telemetry_packet.c/.h`)** kütüphanesiyle **39 baytlık ikili pakete** (`Sync = 0xABCD` + **CRC-16-CCITT**) paketler ve **`USART1` (`9600 bps, 8N1`) → 1. `AS32-TTL-100` LoRa** üzerinden saniyede 1 kez (`1 Hz`) havaya yayınlar.
2. **Kart 2 — Yer İstasyonu Alıcısı (`Hafta4_GS_LoRa_RX`):**
   * **2. `AS32-TTL-100` LoRa** üzerinden havadan gelen baytları **`USART2` (`9600 bps, 8N1`, `USART2_IRQn` kesmesi + 256 baytlık halka tampon)** ile kayıpsız yakalar.
   * Kayan senkronizasyon kelimesi (`0xCD 0xAB`) durum makinesi ve **`telemetry_deserialize()` + CRC-16-CCITT** kontrolü ile paket bütünlüğünü doğrular; her geçerli pakette `PC13` LED'ini yakıp çözülmüş canlı telemetri satırını **`USART1` (`115200 bps`) → CP2102 (`COM8`)** üzerinden bilgisayara aktarır.

Her iki proje STM32CubeIDE (GNU Tools for STM32 `14.3.rel1`) ile **0 hata, 0 uyarı** ile derlenmiş, iki ayrı ST-Link V2 üzerinden aynı anda kendi seri numaralarıyla kartlara yüklenmiş ve **`NOMINAL | ADCS:ON`** modunda kesintisiz **`CRC OK`** kablosuz veri akışı doğrulanmıştır.

---

## 2. Sistem Mimarisi, LoRa Parametreleri ve 39-Bayt Telemetri Protokolü

### 2.1. Uçtan Uca Haberleşme Akışı

`[BMP280 (SPI1) + MPU-6050 (I2C1)] → Kart 1 (STM32 OBC) → USART1 (9600 bps) → 1. AS32-TTL-100 (433 MHz LoRa RF)`  
`~~~ Kablosuz RF Hattı (39 Bayt, 0xABCD + CRC-16-CCITT, 1 Hz) ~~~`  
`2. AS32-TTL-100 (433 MHz LoRa RF) → USART2 IT (9600 bps) → Kart 2 (STM32 GS) → USART1 (115200 bps) → CP2102 (COM8) → PC Canlı Monitör`

### 2.2. Ashining `AS32-TTL-100` LoRa Yapılandırması

| Parametre | Değer | Açıklama |
| :--- | :--- | :--- |
| **RF Yonga / Frekans** | `SX1278` / **`433 MHz`** *(Kanal `0x17`)* | Lisanssız ISM bandı (`410 + 23 = 433 MHz`) |
| **Çalışma Modu** | **Mode 0 — Şeffaf İletim** (`MD0 = GND`, `MD1 = GND`) | UART'a yazılan ham baytlar doğrudan karşı modülün UART'ından çıkar |
| **UART Hızı / Çerçeve** | **`9600 bps`**, `8N1` | Fabrika varsayılanı (`SPED = 0x1A`) |
| **Hava Veri Hızı (Air Rate)** | `2.4 kbps` | 39 baytlık paketin havada kalış süresi ≈ `130 ms`; `1 Hz` (`1000 ms`) yayın aralığı çakışmasız çalışma sağlar |
| **Çıkış Gücü & Besleme** | Maks. `20 dBm` (`100 mW`), `2.5–5.5 V` *(3.3V ile çalıştırıldı)* | Antenler enerji verilmeden önce mutlaka takılı olmalıdır |

### 2.3. OTUSAT 39-Bayt İkili Telemetri Paketi (`TelemetryPacket_t`)

Depodaki [`binary_telemetry_protocol/include/telemetry_packet.h`](https://github.com/AYceren11/OTUSAT-Ayse/blob/main/binary_telemetry_protocol/include/telemetry_packet.h) yapısı birebir STM32 OBC ve Yer İstasyonu yazılımlarına entegre edilmiştir (`#pragma pack(push, 1)`, Little-Endian):

| Bayt Aralığı | Alan Adı | Veri Tipi | Kaynak / Açıklama |
| :--- | :--- | :--- | :--- |
| `0..1` | `sync_word` | `uint16_t` (2B) | Sabit başlangıç belirteci: **`0xABCD`** *(hat üzerinde `0xCD 0xAB`)* |
| `2..5` | `timestamp_ms` | `uint32_t` (4B) | Kart 1 çalışma süresi (`HAL_GetTick()`, ms) |
| `6..9` | `temperature` | `float` (4B) | BMP280 (`SPI1`) gerçek sıcaklık (`°C`) |
| `10..13` | `pressure` | `float` (4B) | BMP280 (`SPI1`) gerçek atmosferik basınç (`hPa`) |
| `14..17` | `battery_voltage` | `float` (4B) | OBC `3.30 V` nominal besleme hattı telemetrisi |
| `18..21` | `battery_current` | `float` (4B) | OBC + sensörler + LoRa nominal akım tahmini (`0.12 A`) |
| `22..33` | `attitude_roll/pitch/yaw` | 3 × `float` (12B) | MPU-6050/6500 (`I2C1`) verilerinden hesaplanan yönelim açıları (`°`) |
| `34..36` | `mode`, `adcs_status`, `camera_status` | 3 × `uint8_t` (3B) | `NOMINAL (2)` / `SAFE (1)`, `ADCS:ON (1)` / `OFF (0)`, `CAM:OFF (0)` |
| `37..38` | `checksum` | `uint16_t` (2B) | `0..36` baytları üzerinden **CRC-16-CCITT** (`Poly: 0x1021`, `Init: 0xFFFF`) |

---

## 3. Donanım Kurulumu ve Fiziksel Bağlantılar

İki Blue Pill kartı breadboard'un **elektriksel olarak birbirinden tamamen izole iki yarısına** yerleştirilmiş, **aralarında hiçbir ortak kablo (güç, GND veya veri) bırakılmamıştır**. Her iki kart da kendi ST-Link V2'sinden `3.18 V` ile bağımsız beslenmiştir.

### 3.1. Kart 1 — Uydu OBC / Verici Bağlantıları

#### A) 1. LoRa (`AS32-TTL-100`) → Kart 1 `USART1` (6 Kablo)
| Kablo Rengi | 1. LoRa Pini | Kart 1 Blue Pill / Breadboard | İşlev |
| :--- | :--- | :--- | :--- |
| **Mavi** | `VCC` | `3.3` *(Micro-USB tarafı)* | `3.3V` besleme |
| **Yeşil** | `GND` | Kart 1 üst mavi `-` hattı *(Kahverengi köprü → 1. `G`)* | Toprak referansı |
| **Siyah** | `MD0` | Kart 1 üst mavi `-` hattı (`GND`) | Normal / Şeffaf Mod (`0`) |
| **Beyaz** | `MD1` | Kart 1 üst mavi `-` hattı (`GND`) | Normal / Şeffaf Mod (`0`) |
| **Gri** | `RXD` | **`PA9`** (`USART1_TX`) | **Çapraz** *(OBC → LoRa, `9600 bps`)* |
| **Mor** | `TXD` | **`PA10`** (`USART1_RX`, `PULLUP`) | **Çapraz** *(LoRa → OBC)* |
| *Boş* | `AUX` | *Bağlı değil* | Kullanılmadı |

#### B) Sensörler → Kart 1 (`SPI1` & `I2C1`)
* **BMP280 (`HW-611`, `SPI1`):** `Mor=VCC↔3.3`, `Mavi=GND↔üst mavi - hattı`, `Turuncu=CSB↔PA4`, `Yeşil=SCL↔PA5`, `Gri=SDO↔PA6`, `Sarı=SDA↔PA7`.
* **MPU-6050 (`GY-521`, `I2C1`):** `Beyaz=VCC↔3.3` *(sağ-alt `PC13` tarafı)*, `Siyah=GND↔üst mavi - hattı`, `Kırmızı=SCL↔PB6`, `Kahverengi=SDA↔PB7`.
* **1. ST-Link V2 (`SN: 07290A1C8118303030303032`):** `Siyah=3V3`, `Beyaz=SWIO`, `Gri=SWCLK`, `Mor=GND`; `BOOT0 = 0`, `BOOT1 = 0`.

### 3.2. Kart 2 — Yer İstasyonu / Alıcı Bağlantıları

#### A) 2. LoRa (`AS32-TTL-100`) → Kart 2 `USART2` (6 Kablo)
| Kablo Rengi | 2. LoRa Pini | Kart 2 Blue Pill / Breadboard | İşlev |
| :--- | :--- | :--- | :--- |
| **Yeşil** | `VCC` | `3.3` *(Micro-USB tarafı)* | `3.3V` besleme |
| **Siyah** | `GND` | Kart 2 sol mavi `-` hattı *(Kahverengi köprü → `G`)* | Toprak referansı |
| **Beyaz** | `MD0` | Kart 2 sol mavi `-` hattı (`GND`) | Normal / Şeffaf Mod (`0`) |
| **Siyah** | `MD1` | Kart 2 sol mavi `-` hattı (`GND`) | Normal / Şeffaf Mod (`0`) |
| **Sarı** | `RXD` | **`PA2`** (`USART2_TX`) | **Çapraz** *(GS → LoRa, `9600 bps`)* |
| **Turuncu** | `TXD` | **`PA3`** (`USART2_RX`, `PULLUP`, `IT`) | **Çapraz** *(LoRa → GS kesmeli alım)* |

#### B) CP2102 USB-TTL (`COM8`) → Kart 2 `USART1` (3 Kablo)
| Kablo Rengi | CP2102 Pini | Kart 2 Blue Pill / Breadboard | İşlev |
| :--- | :--- | :--- | :--- |
| **Turuncu** | `RXD` | **`PA9`** (`USART1_TX`) | **Çapraz** *(GS → PC `115200 bps`)* |
| **Kırmızı** | `TXD` | **`PA10`** (`USART1_RX`) | **Çapraz** *(PC → GS tanılama)* |
| **Kahverengi** | `GND` | Kart 2 sol mavi `-` hattı *(ortak toprak)* | Toprak referansı (`+5V`, `3V3`, `DTR` boş) |

* **2. ST-Link V2 (`SN: 262C16089318303030303032`):** Kart 2 SWD header (`3.18 V`), `BOOT0 = 0`, `BOOT1 = 0`.

### 3.3. Donanım ve Canlı Çalışma Fotoğrafları

| 1. `AS32-TTL-100` LoRa Pin Bağlantıları | BMP280 (`HW-611`) — `SPI1` Bağlantıları |
| :---: | :---: |
| ![1. AS32-TTL-100 LoRa pinleri](medya/01_lora1_as32_pinleri.jpeg) | ![BMP280 SPI pinleri](medya/02_bmp280_spi_pinleri.jpeg) |
| *Şekil 1: 1. LoRa arka pinleri (`MD0=Siyah, MD1=Beyaz, RXD=Gri, TXD=Mor, AUX=boş, VCC=Mavi, GND=Yeşil`) ve 433 MHz SMA anten.* | *Şekil 2: BMP280 üzerinde 6 kablolu SPI bağlantısı (`VCC, GND, SCL, SDA, CSB, SDO`).* |

| MPU-6050 (`GY-521`) — `I2C1` Bağlantıları | Kart 1 (OBC Verici) Pin Yerleşimi |
| :---: | :---: |
| ![MPU-6050 I2C pinleri](medya/03_mpu6050_i2c_pinleri.jpeg) | ![Kart 1 OBC Verici pinleri](medya/04_kart1_obc_verici_pinleri.jpeg) |
| *Şekil 3: MPU-6050 üzerinde 4 kablolu I2C bağlantısı (`VCC=Beyaz, GND=Siyah, SCL=Kırmızı, SDA=Kahverengi`).* | *Şekil 4: Kart 1'de `SPI1 (PA4–PA7)`, `I2C1 (PB6–PB7)`, `USART1 LoRa (PA9–PA10)` ve `BOOT0=0 / BOOT1=0`.* |

| Kart 2 (Yer İstasyonu) + 2. LoRa Pinleri | CP2102 USB-TTL & Yer İstasyonu Genel Görünüm |
| :---: | :---: |
| ![Kart 2 Yer İstasyonu pinleri](medya/05_kart2_gs_alici_pinleri.jpeg) | ![CP2102 ve Yer İstasyonu](medya/06_cp2102_ve_yer_istasyonu.jpeg) |
| *Şekil 5: Kart 2'de `USART2 (PA2/PA3)` → 2. LoRa ve `USART1 (PA9/PA10)` → CP2102 bağlantıları.* | *Şekil 6: CP2102 (`RXD=Turuncu, TXD=Kırmızı, GND=Kahverengi`), 2. ST-Link V2 ve Yer İstasyonu düzeneği.* |

![Canlı kablosuz 433 MHz LoRa çalışma düzeneği](medya/07_canli_kablosuz_lora_duzenegi.jpeg)  
*Şekil 7: İki ayrı ST-Link V2 ve CP2102 (`COM8`) bağlıyken Kart 1 (OBC + BMP280 + MPU-6050 + 1. LoRa) ile Kart 2 (Yer İstasyonu + 2. LoRa) arasında kablosuz 433 MHz telemetri iletimi.*

---

## 4. STM32CubeMX & STM32CubeIDE Yapılandırma Ayarları

| Parametre | `Hafta4_OBC_LoRa_TX` *(Kart 1 — Uydu OBC)* | `Hafta4_GS_LoRa_RX` *(Kart 2 — Yer İstasyonu)* |
| :--- | :--- | :--- |
| **MCU / Debug / Clock** | `STM32F103C8Tx`, `Serial Wire`, **`72 MHz`** (`8 MHz HSE × 9`, `APB1=36 MHz`, `APB2=72 MHz`) | `STM32F103C8Tx`, `Serial Wire`, **`72 MHz`** (`8 MHz HSE × 9`, `APB1=36 MHz`, `APB2=72 MHz`) |
| **`SPI1`** | Full-Duplex Master, Mode 0, `1.125 MHz` (`PA5/PA6/PA7`, `PA4=BMP_CS`) | Kullanılmıyor |
| **`I2C1`** | Standard Mode `100 kHz`, 7-bit (`PB6=SCL`, `PB7=SDA`) | Kullanılmıyor |
| **`USART1`** | **`9600 bps, 8N1`** (`PA9/PA10`, `PA10=PULLUP`) → **1. LoRa TX** | **`115200 bps, 8N1`** (`PA9/PA10`) → **CP2102 (`COM8`) PC Çıktısı** |
| **`USART2`** | Kullanılmıyor | **`9600 bps, 8N1`** (`PA2/PA3`, `PA3=PULLUP`) + **NVIC `USART2_IRQn`** → **2. LoRa RX** |
| **Durum LED'i (`PC13`)** | Active-Low: her LoRa TX paketinde `100 ms` flaş (`NOMINAL`) / `400 ms` (`SAFE`) | Active-Low: her geçerli `CRC OK` paketinde `80 ms` onay flaşı |

---

## 5. Proje ve Dosya Yapısı

| Dosya / Klasör | Görevi |
| :--- | :--- |
| `Hafta4_OBC_LoRa_TX/` | Kart 1 (OBC Verici): `.ioc`, `Inc/telemetry_packet.h`, `Src/telemetry_packet.c`, `Src/main.c`, `Hafta4_OBC_LoRa_TX.elf` |
| `Hafta4_GS_LoRa_RX/` | Kart 2 (Yer İstasyonu Alıcı): `.ioc`, `Inc/telemetry_packet.h`, `Src/telemetry_packet.c`, `Src/main.c`, `Src/stm32f1xx_it.c`, `Hafta4_GS_LoRa_RX.elf` |
| `lora_canli_cikti.txt` | `COM8 @ 115200 8N1` üzerinden havadan yakalanan 12 ardışık `NOMINAL`, `ADCS:ON`, `CRC OK` canlı telemetri satırı |
| `canli_lora_monitor.ps1` & `CANLI_LORA_YER_ISTASYONU_AC.bat` | Yer İstasyonu çıktısını renkli (`CRC OK` yeşil, `ERR` kırmızı) canlı izlemek için tek tıkla açılan monitör |
| `medya/` | 7 adet bağlantı/kurulum fotoğrafı (`01`–`07`) ve canlı 433 MHz LoRa veri akışı videosu (`canli_lora_telemetri_videosu.mp4`) |

---

## 6. Yazılım Mimarisi ve Kod İncelemesi

### 6.1. Kart 1 — OBC Sensör Okuma, Yönelim Hesabı ve 39-Bayt LoRa Yayını (`Hafta4_OBC_LoRa_TX/Src/main.c`)

MPU-6050 / MPU-6500 verilerinden `Roll` ve `Pitch` açıları ivmeölçer vektöründen (`atan2f`, `sqrtf`), `Yaw` açısı jiroskop Z hızı entegrasyonundan hesaplanır; ayrıca 3. haftada tespit edilen `WHO_AM_I = 0x70` (`MPU-6500`) sıcaklık ofseti (`+21.0 °C`) yazılımda otomatik seçilir:

```c
static uint8_t MPU6050_ReadAttitude(float dt_sec)
{
  uint8_t raw[14] = {0};
  if (HAL_I2C_Mem_Read(&hi2c1, mpu_dev_addr, MPU6050_REG_ACCEL_XOUT,
                       I2C_MEMADD_SIZE_8BIT, raw, 14, 100) != HAL_OK)
    return 0U;

  float ax_g = (float)((int16_t)((raw[0]  << 8) | raw[1]))  / 16384.0f;
  float ay_g = (float)((int16_t)((raw[2]  << 8) | raw[3]))  / 16384.0f;
  float az_g = (float)((int16_t)((raw[4]  << 8) | raw[5]))  / 16384.0f;
  float gz_dps = (float)((int16_t)((raw[12] << 8) | raw[13])) / 131.0f;

  g_obc.roll_deg  = atan2f(ay_g, az_g) * RAD_TO_DEG;
  g_obc.pitch_deg = atan2f(-ax_g, sqrtf(ay_g * ay_g + az_g * az_g)) * RAD_TO_DEG;
  if (gz_dps > 0.5f || gz_dps < -0.5f)
  {
    float yaw = g_obc.yaw_deg + gz_dps * dt_sec;
    if (yaw > 180.0f)  { yaw -= 360.0f; }
    if (yaw < -180.0f) { yaw += 360.0f; }
    g_obc.yaw_deg = yaw;
  }
  return 1U;
}
```

Ana döngüde tüm sensör verileri **`TelemetryPacket_t`** yapısına doldurulur, **`telemetry_serialize()`** ile `0xABCD` + **CRC-16-CCITT** üretilir ve 39 baytlık ikili paket `1 Hz` periyotla `AS32-TTL-100` üzerinden havaya gönderilir:

```c
telemetry_packet_init(&g_tx_pkt);
g_tx_pkt.timestamp_ms    = now;
g_tx_pkt.temperature     = g_obc.bmp_ok ? g_obc.bmp_temp_c : g_obc.mpu_temp_c;
g_tx_pkt.pressure        = g_obc.bmp_press_hpa;
g_tx_pkt.battery_voltage = 3.30f;
g_tx_pkt.battery_current = 0.12f;
g_tx_pkt.attitude_roll   = g_obc.roll_deg;
g_tx_pkt.attitude_pitch  = g_obc.pitch_deg;
g_tx_pkt.attitude_yaw    = g_obc.yaw_deg;
g_tx_pkt.mode            = (g_obc.bmp_ok && g_obc.mpu_ok) ? SATELLITE_MODE_NOMINAL : SATELLITE_MODE_SAFE;
g_tx_pkt.adcs_status     = g_obc.mpu_ok ? ADCS_STATUS_ENABLED : ADCS_STATUS_DISABLED;

if (telemetry_serialize(&g_tx_pkt, g_tx_frame, sizeof(g_tx_frame)) == 0)
{
  if (HAL_UART_Transmit(&huart1, g_tx_frame, TELEMETRY_PACKET_SIZE, 200) == HAL_OK)
  {
    g_obc.tx_count++;
    HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_RESET);
    HAL_Delay((g_obc.bmp_ok && g_obc.mpu_ok) ? 100U : 400U);
    HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_SET);
  }
}
```

### 6.2. Kart 2 — Kesmeli LoRa Alımı, Sync-Word Çerçeveleme ve CRC-16 Doğrulaması (`Hafta4_GS_LoRa_RX/Src/main.c`)

`USART2_IRQHandler` → `HAL_UART_RxCpltCallback()` her gelen baytı bloklamadan 256 baytlık halka tampona yazar ve `HAL_UART_ErrorCallback()` gürültü/overrun durumunda alımı otomatik yeniler:

```c
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2)
  {
    uint16_t next_head = (uint16_t)((g_ring_head + 1U) % LORA_RX_RING_SIZE);
    if (next_head != g_ring_tail)
    {
      g_ring[g_ring_head] = g_lora_rx_byte;
      g_ring_head = next_head;
    }
    g_raw_rx_bytes++;
    HAL_UART_Receive_IT(&huart2, &g_lora_rx_byte, 1);
  }
}
```

Ana döngüdeki çerçeveleyici `0xCD 0xAB` (`0xABCD` Little-Endian) başlığını yakalayıp 39 bayt tamamlandığında **`telemetry_deserialize()`** çağırır; CRC-16-CCITT doğrulaması geçen her paket `COM8` üzerinden canlı yazdırılır (CRC hatasında ise `Resync_FrameBuffer()` tampon içinde kaymış bir sonraki `0xCD 0xAB` başlığına anında yeniden senkronize olur).

---

## 7. Derleme, Yükleme ve Canlı 433 MHz LoRa Test Sonuçları

### 7.1. Derleme ve Eş Zamanlı Çift ST-Link V2 Flash Doğrulaması

| Metrik | `Hafta4_OBC_LoRa_TX` *(Kart 1)* | `Hafta4_GS_LoRa_RX` *(Kart 2)* |
| :--- | :--- | :--- |
| **Derleyici Sonucu** | **0 hata, 0 uyarı** (`arm-none-eabi-gcc`) | **0 hata, 0 uyarı** (`arm-none-eabi-gcc`) |
| **Bellek Kullanımı** | `text=20704 B`, `data=96 B`, `bss=2272 B` *(23072 B)* | `text=18620 B`, `data=92 B`, `bss=2588 B` *(21300 B)* |
| **ST-Link V2 Seri No & Voltaj** | `SN: 07290A1C8118303030303032` (`3.18 V`) | `SN: 262C16089318303030303032` (`3.18 V`) |
| **Flash Boyutu & Doğrulama** | `20.31 KB @ 0x08000000` — **Verified OK** | `18.27 KB @ 0x08000000` — **Verified OK** |

### 7.2. İki Aşamalı Canlı Doğrulama

1. **Aşama 1 — İzole RF Bağlantı Testi (Sensörsüz):** Önce iki kart sadece LoRa modülleriyle test edilmiş; Kart 1 otomatik olarak **`SAFE | ADCS:OFF`** moduna geçmiş ve Yer İstasyonu (`COM8`) `#54–#63` paketlerini kesintisiz **`CRC OK`** ile almıştır.
2. **Aşama 2 — Tam Sistem Canlı Testi (BMP280 + MPU-6050 + 433 MHz LoRa):** Sensörler Kart 1'e bağlandığında uydu otomatik olarak **`NOMINAL | ADCS:ON`** moduna geçmiş ve gerçek sensör telemetrisi kablosuz akmaya başlamıştır (`lora_canli_cikti.txt`):

```text
[RX #168 | CRC OK 0x4649 | t=28624ms | NOMINAL | ADCS:ON] T=28.31C P=898.75hPa | Roll=169.4 Pitch=-2.5 Yaw=-28.2deg | V=3.30V I=0.12A
[RX #169 | CRC OK 0x400C | t=29625ms | NOMINAL | ADCS:ON] T=28.31C P=898.72hPa | Roll=169.3 Pitch=-2.6 Yaw=-29.5deg | V=3.30V I=0.12A
[RX #170 | CRC OK 0x0E1D | t=30626ms | NOMINAL | ADCS:ON] T=28.32C P=898.77hPa | Roll=169.4 Pitch=-2.5 Yaw=-30.8deg | V=3.30V I=0.12A
[RX #171 | CRC OK 0xB255 | t=31627ms | NOMINAL | ADCS:ON] T=28.30C P=898.74hPa | Roll=169.3 Pitch=-2.6 Yaw=-32.3deg | V=3.30V I=0.12A
[RX #172 | CRC OK 0x240A | t=32628ms | NOMINAL | ADCS:ON] T=28.30C P=898.71hPa | Roll=169.4 Pitch=-2.8 Yaw=-33.2deg | V=3.30V I=0.12A
[RX #173 | CRC OK 0x1B29 | t=33629ms | NOMINAL | ADCS:ON] T=28.31C P=898.74hPa | Roll=169.5 Pitch=-2.8 Yaw=-35.0deg | V=3.30V I=0.12A
[RX #174 | CRC OK 0xC420 | t=34630ms | NOMINAL | ADCS:ON] T=28.30C P=898.71hPa | Roll=169.3 Pitch=-2.8 Yaw=-36.5deg | V=3.30V I=0.12A
[RX #175 | CRC OK 0x9BA8 | t=35631ms | NOMINAL | ADCS:ON] T=28.29C P=898.69hPa | Roll=169.3 Pitch=-2.7 Yaw=-37.9deg | V=3.30V I=0.12A
[RX #176 | CRC OK 0x226C | t=36632ms | NOMINAL | ADCS:ON] T=28.30C P=898.70hPa | Roll=169.4 Pitch=-2.4 Yaw=-39.0deg | V=3.30V I=0.12A
[RX #177 | CRC OK 0xC4FC | t=37633ms | NOMINAL | ADCS:ON] T=28.27C P=898.66hPa | Roll=169.4 Pitch=-2.6 Yaw=-40.3deg | V=3.30V I=0.12A
[RX #178 | CRC OK 0xA9FE | t=38634ms | NOMINAL | ADCS:ON] T=28.28C P=898.70hPa | Roll=169.2 Pitch=-2.7 Yaw=-41.8deg | V=3.30V I=0.12A
[RX #179 | CRC OK 0xC73F | t=39635ms | NOMINAL | ADCS:ON] T=28.28C P=898.67hPa | Roll=169.4 Pitch=-2.6 Yaw=-43.3deg | V=3.30V I=0.12A
```

* **Canlı Video Kaydı (İki Kart + 433 MHz LoRa + Canlı Yer İstasyonu Ekranı):** [`medya/canli_lora_telemetri_videosu.mp4`](https://github.com/AYceren11/OTUSAT-Ayse/blob/main/otusat%20yeni%20g%C3%B6revler/4.%20Hafta/medya/canli_lora_telemetri_videosu.mp4)

---

## 8. Sahada Karşılaşılan Teknik Sorunlar ve Sistematik Çözümler

1. **Breadboard Bölünmüş Güç Hatları ve Karmaşık Kablolama:** İlk kurulumda sensörler ve LoRa kabloları bir aradayken `2. LoRa`'nın `MD0/MD1` pinlerinin bölünmüş mavi `-` hattının karşı yarısında kalması ve `1. LoRa` besleme/UART hatlarındaki karışıklık nedeniyle RF alımı başlamadı (`RAW_BYTES = 0`).
2. **İzole Alt-Sistem Doğrulama Yöntemi (Divide & Conquer):** Sensörler geçici olarak sökülüp her iki kart sadece **6'şar kabloyla** doğrudan LoRa modüllerine bağlandı; bu sade kurulumda iki kart arasında **anında 100% `CRC OK` kablosuz 433 MHz haberleşme** sağlandı, ardından BMP280 ve MPU-6050 eklenerek ilk denemede `NOMINAL | ADCS:ON` moduna geçildi.
3. **`AS32-TTL-100` `TXD` Hattı Pull-Up Koruması:** `AS32-TTL-100` yongalarının açık-kollektör/zayıf çıkış modunda hattın boşta düşmesini önlemek için hem Kart 1 `PA10` hem Kart 2 `PA3` RX pinlerinde dahili **`GPIO_PULLUP`** etkinleştirildi.
4. **Çift ST-Link V2 Seri Numaralı Programlama:** İki kart aynı anda USB Hub'a bağlıyken `STM32_Programmer_CLI -c port=SWD sn=<SERI_NO> freq=950 mode=UR` komutuyla hiçbir kablo sökülmeden iki kart bağımsız olarak güncellendi.
5. **Donanımsal Floating-Point Olmadan Hafif Biçimlendirme:** `--specs=nano.specs` altında `%f` flash maliyetinden kaçınmak için `Format_Float2()` ve `Format_Float1()` tam sayı ölçekleme yardımcıları kullanılarak Yer İstasyonu bellek ayak izi `18.27 KB` düzeyinde tutuldu.
