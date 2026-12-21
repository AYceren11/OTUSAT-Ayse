# OTUSAT — Yeni Görevler (OBC / COM Yazılım Geliştirme)

Bu klasör, **OTUSAT OBC / COM Yazılım Geliştirici** haftalık görev planı kapsamında geliştirilen STM32 gömülü yazılım uygulamalarını, donanım bağlantı belgelerini, test fotoğraf/videolarını ve teknik raporları içerir.

---

## Haftalık Görev Takibi

| Hafta | Konu | İçerik | Durum |
| :---: | :--- | :--- | :---: |
| **[1. Hafta](./1.%20Hafta/)** | **STM32 ve Gömülü Yazılım Temelleri** | STM32F103C8T6 Blue Pill & ST-Link V2 kurulumu, 72 MHz Clock + SWD ayarları, `LED Blink` ve `Buton Okuma ile LED Kontrolü` uygulamaları, fotoğraf/video kayıtları ve 1. Hafta Raporu ([PDF](./1.%20Hafta/Hafta1_Raporu.pdf) / [MD](./1.%20Hafta/Hafta1_Raporu.md)) | Tamamlandı |
| **[2. Hafta](./2.%20Hafta/)** | **UART ve Haberleşme Temelleri** | İki STM32F103C8T6 Blue Pill arasında `USART1` (`115200 bps`, `8N1`) çift yönlü haberleşme, Polling (`HAL_UART_Transmit/Receive`) + Interrupt (`HAL_UART_Receive_IT`) LED kontrolü, fotoğraf/video ve 2. Hafta Raporu ([PDF](./2.%20Hafta/Hafta2_Raporu.pdf) / [MD](./2.%20Hafta/Hafta2_Raporu.md)) | Tamamlandı |
| **[3. Hafta](./3.%20Hafta/)** | **SPI / I2C ve Sensör Haberleşmesi** | Aynı Blue Pill üzerinde `SPI1` (`BMP280`, `0x58`) + `I2C1` (`MPU-6050/6500`, `0x70`) eş zamanlı sensör okuma, `USART1` + CP2102 (`COM8`, `115200 bps`) canlı telemetri akışı, fotoğraf/videolar ve 3. Hafta Raporu ([PDF](./3.%20Hafta/Hafta3_Raporu.pdf) / [MD](./3.%20Hafta/Hafta3_Raporu.md)) | Tamamlandı |
| **4. Hafta** | Gerçek OBC Yazılımına Katkı | Sensör verilerinin okunması ve LoRa modülleriyle haberleşme | Planlandı |

---

## Canlı Çalışma Önizlemeleri

| 1. Hafta — LED Blink & GPIO | 2. Hafta — İki Blue Pill Çift Yönlü UART | 3. Hafta — SPI (`BMP280`) + I2C (`MPU-6050`) + UART (`CP2102`) |
| :---: | :---: | :---: |
| ![1. Hafta canlı çalışma düzeneği](./1.%20Hafta/medya/03_canli_calisma_duzenegi.jpeg) | ![2. Hafta iki STM32 UART bağlantısı](./2.%20Hafta/medya/01_iki_kart_genel_baglanti.jpeg) | ![3. Hafta canlı çalışma düzeneği](./3.%20Hafta/medya/05_canli_calisma_duzenegi.jpeg) |
| *[1. Hafta](./1.%20Hafta/) — Detaylar, kodlar ve video* | *[2. Hafta](./2.%20Hafta/) — Detaylar, kodlar ve canlı UART videosu* | *[3. Hafta](./3.%20Hafta/) — Detaylar, kodlar, canlı `COM8` çıktısı ve videolar* |
