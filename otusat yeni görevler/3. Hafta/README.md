# 3. Hafta — SPI / I2C ve Sensör Haberleşmesi

**OBC / COM Yazılım Geliştirme** yol haritası 3. hafta görevleri kapsamında aynı **STM32F103C8T6 Blue Pill** üzerinde **`SPI1`** ile **BMP280** basınç/sıcaklık sensörü, **`I2C1`** ile **MPU-6050 / MPU-6500 (`GY-521`)** 6 eksen IMU sensörü eş zamanlı çalıştırılmış ve okunan gerçek zamanlı veriler **`USART1` (`115200 bps, 8N1`) + CP2102 USB-TTL (`COM8`)** üzerinden bilgisayara canlı telemetri olarak aktarılmıştır.

> 📄 **Teknik Rapor:** [**Hafta3_Raporu.pdf**](./Hafta3_Raporu.pdf) *(PDF)* | [**Hafta3_Raporu.md**](./Hafta3_Raporu.md) *(Markdown)*  
> 🎬 **Videolar:** [**Sensör Bağlantıları & LED Doğrulama Videosu**](./medya/sensor_baglantisi_video.mp4) | [**Canlı Seri Port (`COM8`) Veri Akışı Videosu**](./medya/canli_seri_veri_video.mp4)  
> 📊 **Canlı Seri Çıktı Kaydı:** [`seri_port_ciktisi.txt`](./seri_port_ciktisi.txt)

---

## Tamamlanan Görevler

* **SPI vs. I2C Karşılaştırması:** 4 kablolu Full-Duplex `SPI1` (`1.125 MHz`, Mode 0, yazılımsal `CS`) ile 2 kablolu Open-Drain `I2C1` (`100 kHz`, 7-bit adresleme) mimarileri aynı projede uygulandı ve raporda detaylandırıldı.
* **SPI1 Master → BMP280 (`HW-611`, Chip ID `0x58`):** `HAL_SPI_TransmitReceive()` ile full-duplex register okuma/yazma, `0xD0` Chip ID doğrulaması, 24 baytlık fabrika kalibrasyon verisi (`0x88..0x9F`) ve Bosch kompanzasyon formülleriyle canlı **sıcaklık (`27.17 °C`)** ve **basınç (`907.76 hPa` — Ankara ~900 m rakım)**.
* **I2C1 Master → MPU-6050 / MPU-6500 (`GY-521`, `WHO_AM_I = 0x70`):** STM32F1 `I2C BUSY` sıfırlama koruması, uyku modundan çıkarma (`PWR_MGMT_1 = 0x00`) ve `0x3B` adresinden 14 baytlık toplu okuma ile **3 eksen ivmeölçer (`mg`)**, **3 eksen jiroskop (`0.1 °/s`)** ve dahili sıcaklık verisi.
* **USART1 + CP2102 USB-TTL (`COM8`, `115200 bps 8N1`):** Okunan tüm sensör verilerinin `snprintf` ile biçimlendirilerek canlı seri monitöre aktarılması ve doğrulanması.
* **Durum LED'i (`PC13`):** İki sensör de aktifken `300 ms` hızlı, tek sensör aktifken `1000 ms` yavaş, sensör yoksa `2 s` uyarı flaşı.

---

## Canlı Çalışma ve Bağlantı Fotoğrafları

![Canlı çalışma düzeneği — Type-C USB Hub, ST-Link V2, CP2102, Blue Pill, BMP280 ve MPU-6050](./medya/05_canli_calisma_duzenegi.jpeg)  
*Type-C USB Hub üzerinden bağlı ST-Link V2 ve CP2102 (`COM8`), güç LED'leri aktif STM32 Blue Pill, BMP280 (`SPI1`) ve MPU-6050 (`I2C1`) canlı çalışma düzeneği.*

| BMP280 (`HW-611`) — 6 Kablolu SPI Bağlantısı | MPU-6050 (`GY-521`) — 4 Kablolu I2C Bağlantısı |
| :---: | :---: |
| ![BMP280 SPI pin bağlantıları](./medya/01_bmp280_spi_pinleri.jpeg) | ![MPU-6050 I2C pin bağlantıları](./medya/02_mpu6050_i2c_pinleri.jpeg) |
| *`Mor=VCC`, `Mavi=GND`, `Yeşil=SCL`, `Sarı=SDA`, `Turuncu=CSB`, `Gri=SDO`* | *`Beyaz=VCC`, `Siyah=GND`, `Kırmızı=SCL`, `Kahverengi=SDA`* |

| Blue Pill Üzerinde `SPI1` + `I2C1` + `SWD` Pin Yerleşimi | CP2102 USB-TTL — 3 Kablolu `USART1` Bağlantısı |
| :---: | :---: |
| ![Blue Pill sensör bağlantıları](./medya/03_bluepill_sensor_baglantisi.jpeg) | ![CP2102 USB-TTL pin bağlantıları](./medya/04_cp2102_uart_pinleri.jpeg) |
| *`PA4`–`PA7` (`SPI1`), `PB6`–`PB7` (`I2C1`), `3.3V`/`G` ve `BOOT0=0 / BOOT1=0`* | *Yalnızca `Turuncu=RXD↔PA9`, `Kırmızı=TXD↔PA10`, `Kahverengi=GND` (`+5V/3V3/DTR` boş)* |

---

## Canlı Seri Port (`COM8`, `115200 bps 8N1`) Çıktı Örneği

```text
[#1906] BMP280(SPI,0x58) T=27.17C P=907.72hPa | MPU6050(I2C,0x70) Ax=-13 Ay=382 Az=-930mg Gx=40 Gy=69 Gz=-13 T=43.30C
[#1910] BMP280(SPI,0x58) T=27.17C P=907.80hPa | MPU6050(I2C,0x70) Ax=-10 Ay=385 Az=-929mg Gx=42 Gy=75 Gz=-13 T=43.11C
[#1915] BMP280(SPI,0x58) T=27.17C P=907.76hPa | MPU6050(I2C,0x70) Ax=-11 Ay=382 Az=-932mg Gx=39 Gy=75 Gz=-10 T=43.11C
[#1920] BMP280(SPI,0x58) T=27.16C P=907.78hPa | MPU6050(I2C,0x70) Ax=-9 Ay=385 Az=-931mg Gx=41 Gy=73 Gz=-13 T=43.02C
```

> *Fiziksel Doğrulama:* `907.76 hPa` Ankara (~900 m rakım) atmosfer basıncıyla, `√((-10)² + 385² + (-932)²) ≈ 1008 mg ≈ 1.00 g` yerçekimi vektörüyle uyumludur. `WHO_AM_I = 0x70` kart üzerinde `MPU-6500` çekirdeği olduğunu gösterir (`21.0 °C` ofset farkı düzeltildiğinde `43.1 - 15.5 ≈ 27.6 °C`, BMP280'in `27.17 °C` değeriyle örtüşür).

---

## Donanım Bağlantı Özeti

| Modül / Arayüz | Pin Bağlantıları (`Kablo Rengi`) |
| :--- | :--- |
| **BMP280 (`SPI1`)** | `VCC↔3.3` (`Mor`), `GND↔G` (`Mavi`), `CSB↔PA4` (`Turuncu`), `SCL↔PA5` (`Yeşil`), `SDO↔PA6` (`Gri`), `SDA↔PA7` (`Sarı`) |
| **MPU-6050 (`I2C1`)** | `VCC↔3.3` (`Beyaz`), `GND↔Ortak Mavi - Hattı` (`Siyah`), `SCL↔PB6` (`Kırmızı`), `SDA↔PB7` (`Kahverengi`) |
| **CP2102 (`USART1`)** | `RXD↔PA9` (`Turuncu`), `TXD↔PA10` (`Kırmızı`), `GND↔Ortak Mavi - Hattı` (`Kahverengi`); `+5V`, `3V3`, `DTR` boş |
| **ST-Link V2 (`SWD`)** | `3V3` (`Siyah`), `SWIO` (`Beyaz`), `SWCLK` (`Gri`), `GND` (`Mor`); `BOOT0 = 0`, `BOOT1 = 0` |

---

## Klasör İçeriği

| Dosya / Klasör | Açıklama |
| :--- | :--- |
| [`Hafta3_Raporu.pdf`](./Hafta3_Raporu.pdf) | Tüm görseller, SPI/I2C karşılaştırması, kodlar ve canlı doğrulama sonuçlarını içeren PDF rapor |
| [`Hafta3_Raporu.md`](./Hafta3_Raporu.md) | 3. Hafta teknik raporunun Markdown kaynağı |
| [`Hafta3_SPI_I2C_UART_Sensor/`](./Hafta3_SPI_I2C_UART_Sensor/) | STM32CubeIDE projesi (`.ioc`, `Src/main.c`, `Inc/`, `Hafta3_SPI_I2C_UART_Sensor.elf`) |
| [`seri_port_ciktisi.txt`](./seri_port_ciktisi.txt) | `COM8 @ 115200 8N1` üzerinden kaydedilmiş 15 satırlık gerçek sensör çıktısı |
| [`canli_seri_monitor.ps1`](./canli_seri_monitor.ps1) & [`CANLI_SERI_MONITOR_AC.bat`](./CANLI_SERI_MONITOR_AC.bat) | Tek tıkla `COM8` canlı çıktısını izlemek için PowerShell seri monitör betiği |
| [`medya/`](./medya/) | 5 adet bağlantı/kurulum fotoğrafı ve 2 adet doğrulama videosu (`.mp4`) |
