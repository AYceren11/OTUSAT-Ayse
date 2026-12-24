# 4. Hafta — Gerçek OBC Yazılımına Katkı (Sensör + Kablosuz LoRa Haberleşme)

**OBC / COM Yazılım Geliştirme** 4 haftalık yol haritasının final görevinde iki bağımsız **STM32F103C8T6 Blue Pill** arasında **hiçbir fiziksel bağlantı kablosu olmadan %100 kablosuz 433 MHz LoRa (`2 × Ashining AS32-TTL-100`)** uçuş bilgisayarı (OBC) → Yer İstasyonu (GS) haberleşme sistemi kurulmuş ve depodaki gerçek **39 baytlık OTUSAT Binary Telemetry Protocol (`telemetry_packet.c/.h`, `Sync=0xABCD`, `CRC-16-CCITT`)** ile canlı doğrulanmıştır.

> 📄 **Teknik Rapor:** [**Hafta4_Raporu.pdf**](./Hafta4_Raporu.pdf) *(PDF)* | [**Hafta4_Raporu.md**](./Hafta4_Raporu.md) *(Markdown)*  
> 🎬 **Canlı Video:** [**433 MHz Kablosuz LoRa Telemetri Videosu**](./medya/canli_lora_telemetri_videosu.mp4)  
> 📊 **Canlı `COM8` Kaydı:** [`lora_canli_cikti.txt`](./lora_canli_cikti.txt)

---

## Sistem Özeti

* **Kart 1 — Uydu OBC / Verici (`Hafta4_OBC_LoRa_TX`):**
  * **BMP280 (`SPI1`, `0x58`)** sıcaklık & basınç + **MPU-6050 / MPU-6500 (`I2C1`, `0x70`)** ivmeölçer & jiroskop verilerini okur, gerçek zamanlı **Roll / Pitch / Yaw** açılarını hesaplar.
  * Tüm verileri gerçek **`binary_telemetry_protocol`** kütüphanesiyle **39 baytlık ikili pakete** (`0xABCD` + **CRC-16-CCITT**) paketler ve **`USART1` (`9600 bps`) → 1. `AS32-TTL-100` LoRa** üzerinden `1 Hz` ile havaya yayınlar.
* **Kart 2 — Yer İstasyonu / Alıcı (`Hafta4_GS_LoRa_RX`):**
  * **2. `AS32-TTL-100` LoRa → `USART2` (`9600 bps`, `USART2_IRQn` kesmesi + 256 B halka tampon)** ile havadan gelen 39 baytlık paketi yakalar.
  * **`telemetry_deserialize()` + CRC-16-CCITT** doğrulamasından geçen her pakette `PC13` LED onay flaşı yakıp çözülmüş veriyi **`USART1` (`115200 bps`) → CP2102 (`COM8`)** üzerinden bilgisayara aktarır.

---

## Canlı Çalışma ve Bağlantı Fotoğrafları

![Canlı kablosuz 433 MHz LoRa çalışma düzeneği](./medya/07_canli_kablosuz_lora_duzenegi.jpeg)  
*İki ayrı ST-Link V2 ve CP2102 (`COM8`) bağlıyken Kart 1 (OBC + BMP280 + MPU-6050 + 1. LoRa) ile Kart 2 (Yer İstasyonu + 2. LoRa) arasında %100 kablosuz 433 MHz telemetri akışı.*

| 1. `AS32-TTL-100` LoRa Pinleri | BMP280 (`SPI1`) Pinleri | MPU-6050 (`I2C1`) Pinleri |
| :---: | :---: | :---: |
| ![1. LoRa pinleri](./medya/01_lora1_as32_pinleri.jpeg) | ![BMP280 SPI pinleri](./medya/02_bmp280_spi_pinleri.jpeg) | ![MPU-6050 I2C pinleri](./medya/03_mpu6050_i2c_pinleri.jpeg) |
| *`MD0=Siyah, MD1=Beyaz, RXD=Gri, TXD=Mor, VCC=Mavi, GND=Yeşil`* | *6 kablolu `SPI1` bağlantısı* | *4 kablolu `I2C1` bağlantısı* |

| Kart 1 (OBC Verici) Pinleri | Kart 2 (Yer İstasyonu) + 2. LoRa | CP2102 & Yer İstasyonu Genel |
| :---: | :---: | :---: |
| ![Kart 1 OBC pinleri](./medya/04_kart1_obc_verici_pinleri.jpeg) | ![Kart 2 GS pinleri](./medya/05_kart2_gs_alici_pinleri.jpeg) | ![CP2102 ve GS](./medya/06_cp2102_ve_yer_istasyonu.jpeg) |
| *`SPI1 (PA4–PA7)`, `I2C1 (PB6–PB7)`, `USART1 LoRa (PA9–PA10)`* | *`USART2 LoRa (PA2–PA3)` + `USART1 CP2102 (PA9–PA10)`* | *`RXD=Turuncu, TXD=Kırmızı, GND=Kahverengi`* |

---

## Havadan Alınan Canlı 433 MHz LoRa Çıktısı (`COM8`, `115200 bps`)

```text
[RX #168 | CRC OK 0x4649 | t=28624ms | NOMINAL | ADCS:ON] T=28.31C P=898.75hPa | Roll=169.4 Pitch=-2.5 Yaw=-28.2deg | V=3.30V I=0.12A
[RX #170 | CRC OK 0x0E1D | t=30626ms | NOMINAL | ADCS:ON] T=28.32C P=898.77hPa | Roll=169.4 Pitch=-2.5 Yaw=-30.8deg | V=3.30V I=0.12A
[RX #174 | CRC OK 0xC420 | t=34630ms | NOMINAL | ADCS:ON] T=28.30C P=898.71hPa | Roll=169.3 Pitch=-2.8 Yaw=-36.5deg | V=3.30V I=0.12A
[RX #179 | CRC OK 0xC73F | t=39635ms | NOMINAL | ADCS:ON] T=28.28C P=898.67hPa | Roll=169.4 Pitch=-2.6 Yaw=-43.3deg | V=3.30V I=0.12A
```

---

## Klasör İçeriği

| Dosya / Klasör | Açıklama |
| :--- | :--- |
| [`Hafta4_Raporu.pdf`](./Hafta4_Raporu.pdf) | Tüm donanım bağlantıları, 39-bayt protokol tablosu, kodlar, fotoğraflar ve canlı 433 MHz test sonuçlarını içeren PDF rapor |
| [`Hafta4_Raporu.md`](./Hafta4_Raporu.md) | 4. Hafta teknik raporunun Markdown kaynağı |
| [`Hafta4_OBC_LoRa_TX/`](./Hafta4_OBC_LoRa_TX/) | Kart 1 (OBC Verici) STM32CubeIDE projesi (`telemetry_packet.c/.h`, `Src/main.c`, `.ioc`, `.elf`) |
| [`Hafta4_GS_LoRa_RX/`](./Hafta4_GS_LoRa_RX/) | Kart 2 (Yer İstasyonu Alıcı) STM32CubeIDE projesi (`telemetry_packet.c/.h`, `Src/main.c`, `.ioc`, `.elf`) |
| [`lora_canli_cikti.txt`](./lora_canli_cikti.txt) | `COM8` üzerinden kaydedilmiş 12 ardışık `CRC OK` kablosuz telemetri satırı |
| [`canli_lora_monitor.ps1`](./canli_lora_monitor.ps1) & [`CANLI_LORA_YER_ISTASYONU_AC.bat`](./CANLI_LORA_YER_ISTASYONU_AC.bat) | Tek tıkla açılan renkli Yer İstasyonu canlı seri monitör betiği |
| [`medya/`](./medya/) | 7 adet fotoğraf (`01`–`07`) ve canlı LoRa veri akışı videosu (`.mp4`) |
