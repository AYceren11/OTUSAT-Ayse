# 2. Hafta — UART ve Haberleşme Temelleri

**Geliştirici:** Ayşe — OBC / COM Yazılım Geliştirici  
**Donanım:** 2 × STM32F103C8T6 Blue Pill (ARM Cortex-M3, 128 KB Flash, 8 MHz HSE Kristal) + ST-Link V2 (`FW: V2J48S7`)  
**Ortam:** STM32CubeIDE 2.2.0 • STM32CubeMX 6.18.1 • STM32CubeProgrammer v2.23.0 • STM32Cube FW_F1 V1.8.7 (HAL)

> Detaylı teknik açıklamalar, tüm UART/NVIC/Clock ayarları, bağlantı fotoğrafları ve kod incelemesi için: **[Hafta2_Raporu.pdf](./Hafta2_Raporu.pdf)** | **[Hafta2_Raporu.md](./Hafta2_Raporu.md)**

---

## Klasör İçeriği

| Dosya / Klasör | Açıklama |
| :--- | :--- |
| **[Hafta2_Raporu.pdf](./Hafta2_Raporu.pdf)** | 2. Hafta kapsamlı teknik raporu (**PDF**, fotoğraflı ve teslime hazır) |
| **[Hafta2_Raporu.md](./Hafta2_Raporu.md)** | 2. Hafta kapsamlı teknik raporu (Markdown kaynak dosyası) |
| **[Hafta2_UART_Master/](./Hafta2_UART_Master/)** | Kart 1 (Verici — Polling `HAL_UART_Transmit` / `HAL_UART_Receive` + onay flaşı; `.ioc`, `Src/`, `Inc/`, `.elf`) |
| **[Hafta2_UART_Slave_IT/](./Hafta2_UART_Slave_IT/)** | Kart 2 (Alıcı — Interrupt `USART1_IRQn` + `HAL_UART_Receive_IT` + `PC13` LED kontrolü; `.ioc`, `Src/`, `Inc/`, `.elf`) |
| **[medya/](./medya/)** | İki Blue Pill UART bağlantı fotoğrafları ve canlı haberleşme test videosu |

---

## Donanım Bağlantıları (Kart 1 ↔ Kart 2)

| Kablo Rengi | Kart 1 *(Sağdaki — Master)* | Kart 2 *(Soldaki — Slave IT)* | Görev |
| :--- | :--- | :--- | :--- |
| **Mor** | `G` (`GND`) | `G` (`GND`) | Ortak toprak referansı *(şart)* |
| **Gri** | `3.3` (`3.3V`) | `3.3` (`3.3V`) | Tek ST-Link V2 üzerinden her iki karta 3.3V besleme |
| **Mavi** | **`A9`** (`USART1_TX`) | **`A10`** (`USART1_RX`) | Kart 1 → Kart 2 komut hattı *(çapraz)* |
| **Siyah** | **`A10`** (`USART1_RX`) | **`A9`** (`USART1_TX`) | Kart 2 → Kart 1 onay yanıt hattı *(çapraz)* |

* **BOOT Jumper'ları:** Her iki kartta da `BOOT0 = 0`, `BOOT1 = 0` (sarı jumper'lar Micro-USB tarafında).

### Bağlantı Fotoğrafları

![İki Blue Pill UART genel bağlantı düzeneği](./medya/01_iki_kart_genel_baglanti.jpeg)  
*Breadboard üzerinde karşılıklı yerleştirilmiş iki STM32F103C8T6 Blue Pill kartı, 4 kablolu UART + güç bağlantısı ve ST-Link V2.*

| Üstten Pin Bağlantıları (`A9↔A10`, `3.3V`, `GND`) | Yandan Pin Girişleri ve `BOOT0=0` / `BOOT1=0` |
| :---: | :---: |
| ![Üstten UART pin bağlantıları](./medya/02_uart_pin_detay_ustten.jpeg) | ![Yandan UART pin bağlantıları](./medya/03_uart_pin_detay_yandan.jpeg) |
| *Mor (`GND`), Gri (`3.3V`), Mavi (`A9→A10`) ve Siyah (`A10←A9`) bağlantılarının üst görünümü.* | *Breadboard pin girişleri ve her iki kartta `0` (Micro-USB) konumundaki sarı BOOT jumper'ları.* |

---

## Seçilen Temel STM32CubeMX / CubeIDE Ayarları

* **SYS → Debug:** `Serial Wire` (`PA13` SWDIO, `PA14` SWCLK → `__HAL_AFIO_REMAP_SWJ_NOJTAG()`)
* **RCC & Clock Tree:** `8 MHz HSE` → `PLL × 9` → **`SYSCLK = 72 MHz`**, `APB1 = 36 MHz`, `APB2 = 72 MHz`, `FLASH_LATENCY_2`
* **USART1:** `Asynchronous`, **`115200 bps`**, **`8N1`** (`8 Bits`, `No Parity`, `1 Stop Bit`), `PA9` (TX) / `PA10` (RX)
* **NVIC (Kart 2 — `Hafta2_UART_Slave_IT`):** `USART1_IRQn` **Enabled** (`HAL_UART_Receive_IT` + `HAL_UART_RxCpltCallback` + `HAL_UART_ErrorCallback`)
* **GPIO (`LED_PC13`):** `PC13`, `GPIO_Output` (`Push-Pull`), Active-Low

---

## Canlı UART Haberleşme Test Videosu

* **Kart 1**, her ~1,3 saniyede bir `'1'`, `'0'`, `'T'`, `'T'` komutlarını gönderir ve Kart 2'den `"OK:1\r\n"` / `"OK:0\r\n"` yanıtı aldıkça kendi `PC13` LED'inde kısa bir onay flaşı yakar.
* **Kart 2**, gelen komutları donanım kesmesiyle (`HAL_UART_Receive_IT`) yakalayıp kendi `PC13` LED'ini açar/kapatır ve onay yanıtı döner.
* **Video Dosyası:** [Canlı UART Haberleşme Videosunu İzle / İndir (`medya/uart_haberlesme_videosu.mp4`)](./medya/uart_haberlesme_videosu.mp4)

<video src="./medya/uart_haberlesme_videosu.mp4" controls="controls" width="480">
  Tarayıcınız video etiketini desteklemiyorsa videoyu <a href="./medya/uart_haberlesme_videosu.mp4">buradan izleyebilir / indirebilirsiniz</a>.
</video>

---

## Derleme ve Doğrulama Özeti

| Proje | Konfigürasyon | `text` (Flash) | `data` + `bss` (RAM) | Durum |
| :--- | :---: | :---: | :---: | :--- |
| **`Hafta2_UART_Master`** | Debug / Release | `6616 B` / `4048 B` | `1672 B` | 0 hata, 0 uyarı — Kart 1'e yüklendi ve doğrulandı |
| **`Hafta2_UART_Slave_IT`** | Debug / Release | `9208 B` / `5196 B` | `1664 B` | 0 hata, 0 uyarı — Kart 2'ye yüklendi, canlı çift yönlü haberleşme doğrulandı |
