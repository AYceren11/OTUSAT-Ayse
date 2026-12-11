# 1. Hafta — STM32 ve Gömülü Yazılım Temelleri

**Geliştirici:** Ayşe — OBC / COM Yazılım Geliştirici  
**Donanım:** STM32F103C8T6 Blue Pill (ARM Cortex-M3, 128 KB Flash, 8 MHz HSE Kristal) + ST-Link V2 (`FW: V2J48S7`)  
**Ortam:** STM32CubeIDE 2.2.0 • STM32CubeMX 6.18.1 • STM32CubeProgrammer v2.23.0 • STM32Cube FW_F1 V1.8.7 (HAL)

> Detaylı teknik açıklamalar, tüm saat/GPIO ayarları, fotoğraflar ve kod incelemesi için: **[Hafta1_Raporu.pdf](./Hafta1_Raporu.pdf)** | **[Hafta1_Raporu.md](./Hafta1_Raporu.md)**

---

## Klasör İçeriği

| Dosya / Klasör | Açıklama |
| :--- | :--- |
| **[Hafta1_Raporu.pdf](./Hafta1_Raporu.pdf)** | 1. Hafta kapsamlı teknik raporu (**PDF**, fotoğraflı ve baskıya/teslime hazır) |
| **[Hafta1_Raporu.md](./Hafta1_Raporu.md)** | 1. Hafta kapsamlı teknik raporu (Markdown kaynak dosyası) |
| **[Hafta1_LED_Blink/](./Hafta1_LED_Blink/)** | Uygulama 1: Dahili `PC13` LED'ini 500 ms periyotla yakıp söndüren proje (`.ioc`, `Src/`, `Inc/`, `.elf`) |
| **[Hafta1_Buton_LED/](./Hafta1_Buton_LED/)** | Uygulama 2: `PA0` dahili Pull-Up buton okuma + 30 ms debounce ile `PC13` LED kontrol projesi (`.ioc`, `Src/`, `Inc/`, `.elf`) |
| **[medya/](./medya/)** | Donanım bağlantı fotoğrafları, LED açık/kapalı test kareleri ve canlı LED Blink test videosu |

---

## Donanım Bağlantıları (STM32 Blue Pill ↔ ST-Link V2)

| Kablo Rengi | Blue Pill SWD Pini | ST-Link V2 Pini | Görev |
| :--- | :--- | :--- | :--- |
| **Siyah** | `3V3` | **Pin 8 (`3.3V`)** *(alt sıra, 4. kolon)* | 3.3V kart beslemesi (`5.0V` boşta, Micro-USB takılı değil) |
| **Beyaz** | `SWIO` | **Pin 2 (`SWDIO`)** *(alt sıra, 1. kolon)* | SWD veri hattı (`PA13`) |
| **Gri** | `SWCLK` | **Pin 6 (`SWCLK`)** *(alt sıra, 3. kolon)* | SWD saat hattı (`PA14`) |
| **Mor** | `GND` | **Pin 3 (`GND`)** *(üst sıra, 2. kolon)* | Ortak toprak hattı |

* **BOOT Jumper'ları:** `BOOT0 = 0`, `BOOT1 = 0` (sarı jumper'lar Micro-USB tarafında — Main Flash `0x08000000` başlatma).
* **Harici Buton (Uygulama 2):** `PA0` ↔ Buton ↔ `GND` (`GPIO_PULLUP` aktif olduğundan harici direnç gerekmez).

### Bağlantı Fotoğrafları

| Blue Pill Arka Yüz SWD Pinleri | ST-Link V2 ↔ Blue Pill Breadboard Bağlantısı |
| :---: | :---: |
| ![Blue Pill SWD pinleri](./medya/01_bluepill_swd_kablolar.jpeg) | ![ST-Link V2 ve Blue Pill bağlantısı](./medya/02_stlink_bluepill_baglanti.jpeg) |
| *Blue Pill arka yüzündeki 4'lü SWD pinlerine takılı Dupont kabloları: Siyah (`3V3`), Beyaz (`SWIO`), Gri (`SWCLK`), Mor (`GND`).* | *ST-Link V2 10-pin şeması ve breadboard üzerindeki Blue Pill bağlantısı (`BOOT0=0`, `BOOT1=0` Micro-USB tarafında).* |

---

## Seçilen Temel STM32CubeMX / CubeIDE Ayarları

* **SYS → Debug:** `Serial Wire` (`PA13` SWDIO, `PA14` SWCLK → `__HAL_AFIO_REMAP_SWJ_NOJTAG()`)
* **SYS → Timebase:** `SysTick` (1 ms)
* **RCC & Clock Tree:** `8 MHz HSE (Crystal/Ceramic Resonator)` → `PLL × 9` → **`SYSCLK = 72 MHz`**, `HCLK = 72 MHz`, `APB1 = 36 MHz`, `APB2 = 72 MHz`, `FLASH_LATENCY_2`
* **GPIO Çıkış (`LED_PC13`):** `PC13`, `GPIO_Output` (`Push-Pull`), başlangıç `GPIO_PIN_SET` *(Active-Low LED kapalı)*
* **GPIO Giriş (`BTN_PA0`):** `PA0`, `GPIO_Input`, `GPIO_PULLUP` *(2. uygulamada)*

---

## Canlı Test Fotoğrafları ve Videosu

### Tam Çalışma Düzeneği

![Canlı çalışma düzeneği](./medya/03_canli_calisma_duzenegi.jpeg)  
*ST-Link V2 bilgisayara bağlıyken STM32F103C8T6 Blue Pill üzerinde `Hafta1_LED_Blink` uygulamasının çalışması — kırmızı `PWR` güç LED'i ve yeşil `PC13` LED'i aktif.*

### `PC13` LED Blink Döngüsü (500 ms Açık / 500 ms Kapalı)

| `PC13` LED AÇIK (`GPIO_PIN_RESET`) | `PC13` LED KAPALI (`GPIO_PIN_SET`) |
| :---: | :---: |
| ![PC13 LED Açık](./medya/04_pc13_led_acik.jpeg) | ![PC13 LED Kapalı](./medya/05_pc13_led_kapali.jpeg) |
| *Active-Low yapıdaki dahili `PC13` yeşil LED'inin yandığı an.* | *500 ms sonra `HAL_GPIO_TogglePin()` ile LED'in söndüğü an.* |

### LED Yanıp Sönme Test Videosu

* **Video Dosyası:** [LED Yanıp Sönme Videosunu İzle / İndir (`medya/led_blink_500ms.mp4`)](./medya/led_blink_500ms.mp4)

<video src="./medya/led_blink_500ms.mp4" controls="controls" width="480">
  Tarayıcınız video etiketini desteklemiyorsa videoyu <a href="./medya/led_blink_500ms.mp4">buradan izleyebilir / indirebilirsiniz</a>.
</video>

---

## Derleme ve Doğrulama Özeti

| Proje | Konfigürasyon | `text` (Flash) | `data` + `bss` (RAM) | Durum |
| :--- | :---: | :---: | :---: | :--- |
| **`Hafta1_LED_Blink`** | Debug / Release | `4704 B` / `2928 B` | `1584 B` | 0 hata, 0 uyarı — Flash'a yüklendi, fiziksel olarak doğrulandı |
| **`Hafta1_Buton_LED`** | Debug / Release | `4860 B` / `3020 B` | `1592 B` | 0 hata, 0 uyarı — Derlendi ve teste hazır |
