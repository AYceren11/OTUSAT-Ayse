# OTUSAT — Yeni Görevler (OBC / COM Yazılım Geliştirme)

Bu klasör, **OTUSAT OBC / COM Yazılım Geliştirici** haftalık görev planı kapsamında geliştirilen STM32 gömülü yazılım uygulamalarını, donanım bağlantı belgelerini, test fotoğraf/videolarını ve teknik raporları içerir.

---

## Haftalık Görev Takibi

| Hafta | Konu | İçerik | Durum |
| :---: | :--- | :--- | :---: |
| **[1. Hafta](./1.%20Hafta/)** | **STM32 ve Gömülü Yazılım Temelleri** | STM32F103C8T6 Blue Pill & ST-Link V2 kurulumu, 72 MHz Clock + SWD ayarları, `LED Blink` ve `Buton Okuma ile LED Kontrolü` uygulamaları, fotoğraf/video kayıtları ve 1. Hafta Raporu ([PDF](./1.%20Hafta/Hafta1_Raporu.pdf) / [MD](./1.%20Hafta/Hafta1_Raporu.md)) | Tamamlandı |
| **[2. Hafta](./2.%20Hafta/)** | **UART ve Haberleşme Temelleri** | İki STM32F103C8T6 Blue Pill arasında `USART1` (`115200 bps`, `8N1`) çift yönlü haberleşme, Polling (`HAL_UART_Transmit/Receive`) + Interrupt (`HAL_UART_Receive_IT`) LED kontrolü, fotoğraf/video ve 2. Hafta Raporu ([PDF](./2.%20Hafta/Hafta2_Raporu.pdf) / [MD](./2.%20Hafta/Hafta2_Raporu.md)) | Tamamlandı |
| **[3. Hafta](./3.%20Hafta/)** | **SPI / I2C ve Sensör Haberleşmesi** | Aynı Blue Pill üzerinde `SPI1` (`BMP280`, `0x58`) + `I2C1` (`MPU-6050/6500`, `0x70`) eş zamanlı sensör okuma, `USART1` + CP2102 (`COM8`, `115200 bps`) canlı telemetri akışı, fotoğraf/videolar ve 3. Hafta Raporu ([PDF](./3.%20Hafta/Hafta3_Raporu.pdf) / [MD](./3.%20Hafta/Hafta3_Raporu.md)) | Tamamlandı |
| **[4. Hafta](./4.%20Hafta/)** | **Gerçek OBC Yazılımına Katkı (Sensör + LoRa)** | 2 × STM32F103C8T6 + 2 × `AS32-TTL-100` (433 MHz) arasında kablosuz **39-bayt OTUSAT Binary Telemetry (`CRC-16-CCITT`)** aktarımı, BMP280 (`SPI1`) + MPU-6050 (`I2C1`) canlı yönelim/basınç/sıcaklık, Yer İstasyonu (`COM8`), fotoğraf/video ve 4. Hafta Raporu ([PDF](./4.%20Hafta/Hafta4_Raporu.pdf) / [MD](./4.%20Hafta/Hafta4_Raporu.md)) | Tamamlandı |

---

## Canlı Çalışma Önizlemeleri

| 1. Hafta — LED Blink & GPIO | 2. Hafta — İki Blue Pill Çift Yönlü UART |
| :---: | :---: |
| ![1. Hafta canlı çalışma düzeneği](./1.%20Hafta/medya/03_canli_calisma_duzenegi.jpeg) | ![2. Hafta iki STM32 UART bağlantısı](./2.%20Hafta/medya/01_iki_kart_genel_baglanti.jpeg) |
| *[1. Hafta](./1.%20Hafta/) — Detaylar, kodlar ve video* | *[2. Hafta](./2.%20Hafta/) — Detaylar, kodlar ve canlı UART videosu* |

| 3. Hafta — SPI (`BMP280`) + I2C (`MPU-6050`) + UART (`CP2102`) | 4. Hafta — 433 MHz Kablosuz LoRa OBC → Yer İstasyonu (`CRC-16`) |
| :---: | :---: |
| ![3. Hafta canlı çalışma düzeneği](./3.%20Hafta/medya/05_canli_calisma_duzenegi.jpeg) | ![4. Hafta canlı kablosuz LoRa düzeneği](./4.%20Hafta/medya/07_canli_kablosuz_lora_duzenegi.jpeg) |
| *[3. Hafta](./3.%20Hafta/) — Detaylar, kodlar, canlı `COM8` çıktısı ve videolar* | *[4. Hafta](./4.%20Hafta/) — Detaylar, kodlar, canlı 433 MHz LoRa çıktısı ve video* |
