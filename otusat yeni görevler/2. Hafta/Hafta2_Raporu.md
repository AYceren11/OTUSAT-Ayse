# OBC / COM Yazılım Geliştirme — 2. Hafta Uygulama ve Teknik Raporu

**Hazırlayan:** Ayşe — OBC / COM Yazılım Geliştirici  
**Kapsanan Görev:** 2. Hafta — UART ve Haberleşme Temelleri (`GÖREVLERİM.pdf`)  
**Rapor Tarihi:** 11 Aralık 2026  
**Hedef Donanım:** 2 × STM32F103C8T6 Blue Pill (ARM Cortex-M3, 128 KB Flash, 8 MHz HSE Kristal)  
**Programlayıcı:** ST-Link V2 (`SN: 07290A1C8118303030303032`, `FW: V2J48S7`)  
**Kullanılan Yazılımlar:** STM32CubeIDE 2.2.0, STM32CubeMX 6.18.1, STM32CubeProgrammer v2.23.0, STM32Cube FW_F1 V1.8.7 (HAL)  
**GitHub Deposu:** [https://github.com/AYceren11/OTUSAT-Ayse](https://github.com/AYceren11/OTUSAT-Ayse)  
**2. Hafta Klasörü (GitHub):** [OTUSAT-Ayse / otusat yeni görevler / 2. Hafta](https://github.com/AYceren11/OTUSAT-Ayse/tree/main/otusat%20yeni%20g%C3%B6revler/2.%20Hafta)

---

## 1. Özet

Bu çalışmada 2. hafta hedefleri kapsamında **asenkron seri haberleşme (UART)** protokolü, **baud rate / `8N1` veri çerçevesi**, **polling (`HAL_UART_Transmit` / `HAL_UART_Receive`)** ve **donanım kesmesi (`USART1_IRQn` / `HAL_UART_Receive_IT`)** mekanizmaları **iki adet STM32F103C8T6 Blue Pill** kartı arasında gerçek çift yönlü (full-duplex) haberleşme kurularak uygulanmıştır:

1. **`Hafta2_UART_Master` (Kart 1 — Verici & Polling Doğrulayıcı):** `USART1` (`115200 bps`, `8N1`) üzerinden sırayla `'1'`, `'0'`, `'T'`, `'T'` komutlarını `HAL_UART_Transmit()` ile gönderir; Kart 2'den gelen `"OK:1\r\n"` / `"OK:0\r\n"` onay yanıtını `HAL_UART_Receive()` ile alıp her başarılı yanıtta kendi `PC13` LED'inde kısa bir onay flaşı (120 ms) yakar.
2. **`Hafta2_UART_Slave_IT` (Kart 2 — Interrupt Tabanlı Komut Alıcı & LED Kontrolü):** NVIC `USART1` global kesmesi ve `HAL_UART_Receive_IT()` ile gelen komutları ana döngüyü bloklamadan yakalar, `HAL_UART_RxCpltCallback()` üzerinden bayrak set eder; ana döngüde komuta göre dahili `PC13` LED'ini açar/kapatır/tersler ve Kart 1'e 6 baytlık onay yanıtı (`"OK:1\r\n"` veya `"OK:0\r\n"`) döner.

Her iki proje STM32CubeIDE ile **0 hata, 0 uyarı** ile derlenmiş, sırayla Kart 1 ve Kart 2'ye yüklenmiş ve iki kartın canlı olarak karşılıklı haberleştiği fiziksel olarak doğrulanmıştır.

---

## 2. UART Haberleşme ve Kesme (Interrupt) Temelleri

* **Asenkron Çalışma:** UART haberleşmesinde ayrı bir saat (clock) hattı bulunmaz. Bu nedenle iki cihazın aynı baud rate'e (`115200 bps`) ayarlanması, **TX–RX hatlarının çapraz bağlanması** ve **ortak GND** referansının paylaşılması zorunludur.
* **Veri Çerçevesi (`8N1`):** Her karakter 10 bitlik çerçeveyle taşınır: `1 Start biti (LOW)` + `8 Veri biti (LSB → MSB)` + `Parity yok (None)` + `1 Stop biti (HIGH)`. `115200 bps` hızında 1 bayt ≈ `86.8 µs` sürede iletilir.
* **Polling vs. Interrupt:**
  * *Polling (`HAL_UART_Receive`)* yönteminde işlemci veri gelene kadar timeout süresi boyunca bekler (Kart 1'de yanıt doğrulama için kullanıldı).
  * *Interrupt (`HAL_UART_Receive_IT` + `USART1_IRQHandler`)* yönteminde işlemci boşa beklemez; UART alım tamponuna (DR) bir bayt düştüğünde donanım kesmesi tetiklenir, `HAL_UART_RxCpltCallback()` yalnızca baytı kaydedip bayrak kaldırır ve kesmeyi yeniden kurar (Kart 2'de kullanıldı). Bu mimari OBC uçuş yazılımlarında sensör okuma ve telekomut dinlemenin eş zamanlı çalışabilmesi için kritiktir.

---

## 3. Donanım Kurulumu ve Fiziksel Bağlantılar

### 3.1. İki STM32 Blue Pill Arasındaki Bağlantılar (Kart 1 ↔ Kart 2)

Breadboard üzerine iki adet STM32F103C8T6 Blue Pill karşılıklı olarak yerleştirildi (sağdaki **Kart 1 = Verici/Master**, soldaki 180° ters konumdaki **Kart 2 = Alıcı/Slave**). İki kart arasına 4 adet erkek-erkek jumper kablo takıldı:

| Kablo Rengi | Kart 1 *(Sağdaki — Master)* | Kart 2 *(Soldaki — Slave IT)* | İşlev |
| :--- | :--- | :--- | :--- |
| **Mor** | `G` (`GND`) | `G` (`GND`) | Ortak toprak referansı *(şart)* |
| **Gri** | `3.3` (`3.3V`) | `3.3` (`3.3V`) | Tek ST-Link V2 üzerinden her iki karta 3.3V besleme |
| **Mavi** | **`A9`** (`USART1_TX`) | **`A10`** (`USART1_RX`) | Kart 1 → Kart 2 komut hattı *(çapraz)* |
| **Siyah** | **`A10`** (`USART1_RX`) | **`A9`** (`USART1_TX`) | Kart 2 → Kart 1 onay yanıt hattı *(çapraz)* |

### 3.2. ST-Link V2 Programlama Sırası ve BOOT Jumper'ları

* **BOOT Jumper'ları:** Her iki Blue Pill kartında da sarı `BOOT0` ve `BOOT1` jumper'ları **`0` (Micro-USB)** tarafındadır (Main Flash `0x08000000` başlatma).
* **Sıralı Programlama:**
  1. Önce ST-Link V2 sağdaki **Kart 1**'in SWD header'ına (`3V3`, `SWIO`, `SWCLK`, `GND`) takılıyken `Hafta2_UART_Master.elf` yüklendi.
  2. Ardından ST-Link V2 USB'den çıkarılıp 4'lü siyah SWD konnektörü **180° çevrilerek** soldaki **Kart 2**'nin SWD header'ına takıldı (Kart 2 ters konumda olduğundan Siyah=`3V3` üst `3.3`/`PC13` tarafında, Mor=`GND` alt `VB`/`PWR` tarafında) ve `Hafta2_UART_Slave_IT.elf` yüklendi.
  3. Ortak `3.3V` ve `GND` hatları sayesinde ST-Link V2 Kart 2'ye takılıyken her iki kart da `3.18 V` ile eş zamanlı beslenerek canlı UART haberleşmesine başladı.

#### Bağlantı Fotoğrafları

![İki STM32 Blue Pill genel bağlantı düzeneği](medya/01_iki_kart_genel_baglanti.jpeg)  
*Şekil 1: Breadboard üzerinde karşılıklı yerleştirilmiş iki STM32F103C8T6 Blue Pill kartı, 4 kablolu UART + güç bağlantısı ve ST-Link V2 programlayıcı.*

| Üstten Yakın Pin Bağlantıları (`A9↔A10`, `3.3V`, `GND`) | Yandan Pin Girişleri ve `BOOT0=0` / `BOOT1=0` Konumu |
| :---: | :---: |
| ![Üstten UART pin bağlantıları](medya/02_uart_pin_detay_ustten.jpeg) | ![Yandan UART pin bağlantıları](medya/03_uart_pin_detay_yandan.jpeg) |
| *Mor (`GND↔GND`), Gri (`3.3V↔3.3V`), Mavi (Kart 1 `A9` ↔ Kart 2 `A10`) ve Siyah (Kart 1 `A10` ↔ Kart 2 `A9`) bağlantılarının üst görünümü.* | *Breadboard pin hizalaması ve her iki kartta Micro-USB tarafında (`0`) duran sarı BOOT jumper'larının yandan görünümü.* |

---

## 4. STM32CubeMX & STM32CubeIDE Yapılandırma Ayarları

Her iki projede de temel MCU, SWD ve 72 MHz saat ayarları 1. haftadaki mimari üzerine kurularak **`USART1`** çevre birimi eklendi:

### 4.1. Ortak Sistem ve Saat Ayarları

| Parametre | Seçilen Değer |
| :--- | :--- |
| **MCU / Paket / FW** | `STM32F103C8Tx` (`LQFP48`), `STM32CubeIDE`, `STM32Cube FW_F1 V1.8.7` |
| **SYS → Debug** | `Serial Wire` (`PA13` SWDIO, `PA14` SWCLK → `__HAL_AFIO_REMAP_SWJ_NOJTAG()`) |
| **SYS → Timebase** | `SysTick` (1 ms) |
| **RCC → Clock Tree** | `8 MHz HSE (Crystal/Ceramic Resonator)` → `PLL × 9` → **`SYSCLK = 72 MHz`**, `HCLK = 72 MHz`, `APB1 = 36 MHz`, `APB2 = 72 MHz`, `FLASH_LATENCY_2` |
| **GPIO Çıkış (`LED_PC13`)** | `PC13`, `GPIO_Output` (`Push-Pull`), başlangıç `GPIO_PIN_SET` *(Active-Low LED kapalı)* |

### 4.2. USART1 ve NVIC (Kesme) Ayarları

| Parametre | `Hafta2_UART_Master` (Kart 1) | `Hafta2_UART_Slave_IT` (Kart 2) |
| :--- | :--- | :--- |
| **Çevre Birimi & Mod** | `USART1` — `Asynchronous` | `USART1` — `Asynchronous` |
| **TX / RX Pinleri** | `PA9` (`AF_PP`, High) / `PA10` (`Input`, NoPull) | `PA9` (`AF_PP`, High) / `PA10` (`Input`, NoPull) |
| **Baud Rate** | `115200 Bits/s` | `115200 Bits/s` |
| **Veri Çerçevesi** | `8 Bits`, `Parity: None`, `1 Stop Bit` (`8N1`) | `8 Bits`, `Parity: None`, `1 Stop Bit` (`8N1`) |
| **Akış Kontrolü / Oversampling** | `None` / `16 Samples` | `None` / `16 Samples` |
| **NVIC `USART1_IRQn`** | Kapalı *(Polling modu)* | **Aktif** *(Preemption Priority `0`, SubPriority `0`)* |

---

## 5. Proje ve Dosya Yapısı

Projeler hem **STM32CubeIDE workspace** (`C:\Users\drayc\STM32CubeIDE\workspace_2.2.0\`) içerisine doğrudan içe aktarılıp derlendi hem de teslim klasörüne (`otusat\Hafta2\`) ve GitHub'a (`otusat yeni görevler/2. Hafta/`) eklendi:

| Dosya / Klasör | Görevi |
| :--- | :--- |
| `Hafta2_UART_Master/` | Kart 1 (Verici) projesi: `.ioc`, `Inc/`, `Src/`, `Hafta2_UART_Master.elf` |
| `Hafta2_UART_Slave_IT/` | Kart 2 (Interrupt Alıcı) projesi: `.ioc`, `Inc/`, `Src/`, `Hafta2_UART_Slave_IT.elf` |
| `Src/main.c` | `MX_USART1_UART_Init()`, komut gönderme/alma akışı ve `HAL_UART_RxCpltCallback()` / `HAL_UART_ErrorCallback()` fonksiyonları |
| `Src/stm32f1xx_hal_msp.c` | `HAL_UART_MspInit()` içinde `__HAL_RCC_USART1_CLK_ENABLE()`, `PA9`/`PA10` pin ayarları ve Kart 2'de `HAL_NVIC_EnableIRQ(USART1_IRQn)` |
| `Src/stm32f1xx_it.c` | Kart 2'de `USART1_IRQHandler()` kesme vektörü (`HAL_UART_IRQHandler(&huart1)` çağrısı) |
| `medya/` | Bağlantı fotoğrafları (`01`–`03`) ve canlı UART haberleşme videosu (`uart_haberlesme_videosu.mp4`) |

---

## 6. Uygulama 1: Polling Tabanlı UART Verici (`Hafta2_UART_Master` — Kart 1)

### 6.1. Çalışma Mantığı

* Açılışta 800 ms beklenerek Kart 2'nin kesmeli dinlemeyi başlatması sağlanır.
* Ana döngüde `{'1', '0', 'T', 'T'}` komut dizisi sırayla `HAL_UART_Transmit(&huart1, &cmd, 1, 100)` ile gönderilir.
* Hemen ardından `HAL_UART_Receive(&huart1, rx_ack, 6, 300)` ile Kart 2'den 6 baytlık onay yanıtı (`"OK:1\r\n"` veya `"OK:0\r\n"`) beklenir.
* Geçerli yanıt alındığında `ack_ok_count` artırılır, yanıt `last_rx_ack` tamponuna kaydedilir ve Kart 1'in kendi `PC13` LED'i **120 ms** yakılıp söndürülerek görsel onay verilir.

### 6.2. Kod (`Hafta2_UART_Master/Src/main.c`)

```c
volatile uint32_t tx_cmd_count = 0;
volatile uint32_t ack_ok_count = 0;
volatile uint32_t ack_timeout_count = 0;
uint8_t last_rx_ack[8] = {0};

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_USART1_UART_Init();

  /* Komut dizisi: '1' (Ac), '0' (Kapat), 'T' (Toggle->Ac), 'T' (Toggle->Kapat) */
  const uint8_t cmd_seq[] = { '1', '0', 'T', 'T' };
  const uint32_t cmd_count = sizeof(cmd_seq) / sizeof(cmd_seq[0]);
  uint32_t cmd_idx = 0;

  HAL_Delay(800);

  while (1)
  {
    uint8_t cmd = cmd_seq[cmd_idx];
    uint8_t rx_ack[6] = {0};

    /* Polling tabanli UART gonderme (HAL_UART_Transmit) */
    if (HAL_UART_Transmit(&huart1, &cmd, 1, 100) == HAL_OK)
    {
      tx_cmd_count++;

      /* Kart 2'den 6 baytlik onay yaniti bekle ("OK:1\r\n" veya "OK:0\r\n") */
      if (HAL_UART_Receive(&huart1, rx_ack, 6, 300) == HAL_OK &&
          rx_ack[0] == 'O' && rx_ack[1] == 'K')
      {
        ack_ok_count++;
        memcpy(last_rx_ack, rx_ack, 6);
        last_rx_ack[6] = '\0';

        /* Onay alindigini Kart 1'in kendi PC13 LED'inde kisa bir flasla goster */
        HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_RESET);
        HAL_Delay(120);
        HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_SET);
      }
      else
      {
        ack_timeout_count++;
        __HAL_UART_CLEAR_OREFLAG(&huart1);
      }
    }

    cmd_idx = (cmd_idx + 1U) % cmd_count;
    HAL_Delay(1200);
  }
}
```

### 6.3. Derleme ve Yükleme Sonucu

* **Derleme:** **0 hata, 0 uyarı** (`Debug`: `text = 6616 B`, `data = 12 B`, `bss = 1660 B` | `Release`: `text = 4048 B`)
* **Karta Yükleme:** `Hafta2_UART_Master.elf` (`6.47 KB`) Kart 1 Flash'ına (`0x08000000`) yazdırılıp doğrulandı.

---

## 7. Uygulama 2: Interrupt Tabanlı UART Komut Alıcı & LED Kontrolü (`Hafta2_UART_Slave_IT` — Kart 2)

### 7.1. Çalışma Mantığı

* `main()` başlangıcında `HAL_UART_Receive_IT(&huart1, &rx_buf, 1)` çağrılarak 1 baytlık kesmeli alım kurulur.
* Kart 1'den bir komut baytı geldiğinde `USART1_IRQHandler()` → `HAL_UART_IRQHandler(&huart1)` → `HAL_UART_RxCpltCallback()` tetiklenir.
* Kesme fonksiyonunun hızlı ve bloklayıcı olmaması için callback içinde yalnızca gelen komut `volatile` değişkene (`rx_cmd`) kopyalanır, `cmd_ready = 1` bayrağı kaldırılır ve bir sonraki bayt için `HAL_UART_Receive_IT()` hemen yeniden başlatılır.
* Ana döngü (`while(1)`) `cmd_ready` bayrağını gördüğünde komutu işler (`'1'`→Aç, `'0'`→Kapat, `'T'`/`'t'`→Toggle), `PC13` LED'ini günceller ve 6 baytlık onay yanıtını (`"OK:1\r\n"` veya `"OK:0\r\n"`) `HAL_UART_Transmit()` ile geri gönderir.
* Ek olarak `HAL_UART_ErrorCallback()` ile hat gürültüsü veya Overrun durumunda kesmeli alım otomatik olarak kurtarılır.

### 7.2. Kodlar

**`Src/stm32f1xx_it.c` (USART1 Global Kesme İşleyicisi):**
```c
void USART1_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart1);
}
```

**`Src/main.c` (Interrupt Callback, Hata Kurtarma ve Komut İşleme):**
```c
volatile uint8_t rx_cmd = 0;
volatile uint8_t cmd_ready = 0;
volatile uint32_t rx_irq_count = 0;
volatile uint8_t led_is_on = 0;
uint8_t rx_buf = 0;

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_USART1_UART_Init();

  /* Interrupt tabanli 1 baytlik UART alimini baslat */
  HAL_UART_Receive_IT(&huart1, &rx_buf, 1);

  while (1)
  {
    if (cmd_ready)
    {
      uint8_t cmd = rx_cmd;
      cmd_ready = 0;
      const char *resp = "ERR!\r\n";

      switch (cmd)
      {
        case '1':
          HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_RESET);
          led_is_on = 1U;
          resp = "OK:1\r\n";
          break;

        case '0':
          HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_SET);
          led_is_on = 0U;
          resp = "OK:0\r\n";
          break;

        case 'T':
        case 't':
          HAL_GPIO_TogglePin(LED_PC13_GPIO_Port, LED_PC13_Pin);
          led_is_on = (HAL_GPIO_ReadPin(LED_PC13_GPIO_Port, LED_PC13_Pin) == GPIO_PIN_RESET) ? 1U : 0U;
          resp = led_is_on ? "OK:1\r\n" : "OK:0\r\n";
          break;

        default:
          resp = "ERR!\r\n";
          break;
      }

      HAL_UART_Transmit(&huart1, (uint8_t *)resp, (uint16_t)strlen(resp), 100);
    }
  }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    rx_cmd = rx_buf;
    cmd_ready = 1U;
    rx_irq_count++;
    HAL_UART_Receive_IT(&huart1, &rx_buf, 1);
  }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    __HAL_UART_CLEAR_OREFLAG(huart);
    __HAL_UART_CLEAR_NEFLAG(huart);
    __HAL_UART_CLEAR_FEFLAG(huart);
    HAL_UART_Receive_IT(&huart1, &rx_buf, 1);
  }
}
```

### 7.3. Derleme, Yükleme ve Canlı Test Sonucu

* **Derleme:** **0 hata, 0 uyarı** (`Debug`: `text = 9208 B`, `data = 12 B`, `bss = 1652 B` | `Release`: `text = 5196 B`)
* **Karta Yükleme:** `Hafta2_UART_Slave_IT.elf` (`9.00 KB`) Kart 2 Flash'ına (`0x08000000`) yazdırılıp doğrulandı.
* **Canlı Doğrulama:** İki kart aynı anda çalıştırıldığında Kart 1'den gönderilen komutların Kart 2 tarafından kesmeyle yakalanıp `PC13` LED'ini sırayla açıp kapattığı ve Kart 2'nin döndüğü `"OK:1"` / `"OK:0"` yanıtlarının Kart 1'in kendi `PC13` LED'inde anlık onay flaşlarıyla doğrulandığı gözlendi.
* **Canlı Test Videosu:** [UART Haberleşme Videosu (`uart_haberlesme_videosu.mp4` — GitHub)](https://github.com/AYceren11/OTUSAT-Ayse/blob/main/otusat%20yeni%20g%C3%B6revler/2.%20Hafta/medya/uart_haberlesme_videosu.mp4)
