# OBC / COM Yazılım Geliştirme — 1. Hafta Uygulama ve Teknik Raporu

**Hazırlayan:** Ayşe — OBC / COM Yazılım Geliştirici  
**Kapsanan Görev:** 1. Hafta — STM32 ve Gömülü Yazılım Temelleri (`GÖREVLERİM.pdf`)  
**Rapor Tarihi:** 11 Aralık 2026  
**Hedef Donanım:** STM32F103C8T6 Blue Pill (ARM Cortex-M3, 128 KB Flash, 8 MHz HSE Kristal)  
**Programlayıcı:** ST-Link V2 (`SN: 07290A1C8118303030303032`, `FW: V2J48S7`)  
**Kullanılan Yazılımlar:** STM32CubeIDE 2.2.0, STM32CubeMX 6.18.1, STM32CubeProgrammer v2.23.0, STM32Cube FW_F1 V1.8.7 (HAL)  
**GitHub Deposu:** [https://github.com/AYceren11/OTUSAT-Ayse](https://github.com/AYceren11/OTUSAT-Ayse)  
**1. Hafta Klasörü (GitHub):** [OTUSAT-Ayse / otusat yeni görevler / 1. Hafta](https://github.com/AYceren11/OTUSAT-Ayse/tree/main/otusat%20yeni%20g%C3%B6revler/1.%20Hafta)

---

## 1. Özet

Bu çalışmada 1. hafta hedefleri kapsamında STM32F103C8T6 Blue Pill kartının ST-Link V2 ile fiziksel bağlantısı doğrulanmış, **STM32CubeMX / STM32CubeIDE** üzerinde 72 MHz sistem saati ve SWD hata ayıklama arayüzü ile iki adet gömülü uygulama geliştirilmiştir:

1. **`Hafta1_LED_Blink`:** Kart üzerindeki dahili `PC13` LED'ini 500 ms periyotla yakıp söndüren dijital çıkış uygulaması (derlendi, karta yüklendi ve fiziksel olarak doğrulandı).
2. **`Hafta1_Buton_LED`:** `PA0` pininden dahili Pull-Up ve yazılımsal debounce ile buton okuyarak `PC13` LED'ini kontrol eden dijital giriş/çıkış uygulaması (derlendi ve teslim için hazırlandı).

---

## 2. Donanım Kurulumu ve Fiziksel Bağlantılar

### 2.1. Breadboard ve Kart Yerleşimi

* **STM32F103C8T6 Blue Pill** kartı, iki yanındaki 20'şer pinlik header'lar breadboard'un orta kanalının (yarığının) iki tarafına gelecek şekilde yerleştirildi. Böylece sol ve sağ pin sıraları birbirinden tamamen izole kaldı.
* Kart üzerindeki **`8.000 MHz`** harici kristal (HSE), dahili kullanıcı LED'i (**`PC13`**, Active-Low) ve donanımsal sıfırlama butonu (**`RESRT`**) incelendi.
* Blue Pill üzerinde kullanıcı butonu bulunmadığı (`RESRT` butonu yalnızca MCU'yu resetlediği) için 2. uygulamada buton girişi harici pin (`PA0`) olarak tasarlandı.

### 2.2. BOOT0 ve BOOT1 Jumper Ayarları

Blue Pill üzerindeki iki sarı jumper (`BOOT0` ve `BOOT1`), mikrodenetleyicinin açılışta hangi bellekten başlayacağını belirler:

| Jumper | Konum | Lojik Değer | Açıklama |
| :--- | :--- | :---: | :--- |
| **BOOT0** | Micro-USB tarafında | `0` (GND) | Programın **Main Flash (`0x08000000`)** üzerinden çalışması için gerekli |
| **BOOT1** | Micro-USB tarafında | `0` (GND) | Standart Flash açılış yapılandırması |

> **Gözlem:** Test sırasında jumper'lar STM32 çipi tarafına (`1` konumuna) alındığında kart Main Flash'tan çıkıp bootloader/SRAM moduna geçtiği için `PC13` LED'i söndü; jumper'lar tekrar Micro-USB tarafına (`0` konumuna) alınıp `RESRT` basıldığında LED kaldığı yerden düzenli olarak yanıp sönmeye devam etti.

### 2.3. ST-Link V2 ↔ STM32 Blue Pill Bağlantıları

ST-Link V2 üzerindeki 10 pinli konnektör **yazılı yüzü ve plastik çentiği yukarı bakarken** üst sıra tek numaralı pinler (`1, 3, 5, 7, 9`), alt sıra çift numaralı pinlerdir (`2, 4, 6, 8, 10`):

```text
ST-Link V2 (Çentik / Yazılı Yüz Yukarıda):
  Üst Sıra (Tek) : [1: RST]   [3: GND]  [5: SWIM]  [7: 3.3V] [9: 5.0V]
  Alt Sıra (Çift): [2: SWDIO] [4: GND]  [6: SWCLK] [8: 3.3V] [10: 5.0V]
```

Blue Pill'in arka/uç kısmındaki 4'lü SWD header'ı ile ST-Link V2 arasında yapılan birebir kablo bağlantıları aşağıdaki gibidir:

| Kablo Rengi | Blue Pill SWD Pini | ST-Link V2 Pini | İşlev |
| :--- | :--- | :--- | :--- |
| **Siyah** | `3V3` | **Pin 8 (`3.3V`)** *(alt sıra, 4. kolon)* | Karta 3.3V güç beslemesi (`5.0V` pinleri 9–10 boş bırakıldı) |
| **Beyaz** | `SWIO` | **Pin 2 (`SWDIO`)** *(alt sıra, 1. kolon — `▲` köşesi)* | Çift yönlü SWD veri hattı (`PA13`) |
| **Gri** | `SWCLK` | **Pin 6 (`SWCLK`)** *(alt sıra, 3. kolon — çentiğin altı)* | SWD saat hattı (`PA14`) |
| **Mor** | `GND` | **Pin 3 (`GND`)** *(üst sıra, 2. kolon)* | Ortak toprak referansı |

**Güvenlik Notları:**
* Besleme doğrudan ST-Link V2'nin `3.3V` pininden sağlandığı için Blue Pill'in Micro-USB girişi bilgisayara **aynı anda bağlanmadı** (çift güç kaynağı çakışması önlendi).
* Not: Kablo renklerinde siyah `3V3` ve mor `GND` için kullanılmıştır; iki uç eşleştiği için elektriksel olarak tamamen doğrudur, ancak ileride yeni bağlantılar eklerken bu renk eşleşmesi dikkate alınmalıdır.

#### Bağlantı Fotoğrafları

| Blue Pill Arka Yüz SWD Pinleri (`3V3`, `SWIO`, `SWCLK`, `GND`) | ST-Link V2 ↔ Blue Pill Breadboard Bağlantısı |
| :---: | :---: |
| ![Blue Pill SWD pin bağlantısı](medya/01_bluepill_swd_kablolar.jpeg) | ![ST-Link V2 ve Blue Pill bağlantısı](medya/02_stlink_bluepill_baglanti.jpeg) |
| *Blue Pill arka yüzündeki 4'lü SWD pinlerine takılı renkli Dupont kabloları: Siyah (`3V3`), Beyaz (`SWIO`), Gri (`SWCLK`), Mor (`GND`).* | *ST-Link V2 10-pin şeması ve breadboard üzerindeki Blue Pill ile yapılan SWD bağlantısının genel görünümü (`BOOT0=0`, `BOOT1=0` Micro-USB tarafında).* |

### 2.4. Harici Buton Bağlantı Şeması (2. Uygulama İçin)

`Hafta1_Buton_LED` projesinde `PA0` pini dahili **Pull-Up (`GPIO_PULLUP`)** ile yapılandırıldığı için harici direnç gerekmez. İleride buton veya tek bir jumper kablo ile fiziksel test yapılacağı zaman bağlantı şu şekilde yapılır:

| Bileşen Ucu | STM32 Blue Pill Pini | Açıklama |
| :--- | :--- | :--- |
| Buton 1. Bacak | **`PA0`** (`A0` etiketi) | Dahili Pull-Up aktif dijital giriş (`BTN_PA0`) |
| Buton 2. Bacak | **`GND`** (`G` etiketi) | Basıldığında `PA0` pinini `0V` (LOW) seviyesine çeker |

### 2.5. ST-Link V2 ve MCU Bağlantı Doğrulaması

Bağlantı yapıldıktan sonra `STM32_Programmer_CLI.exe` ile hedef mikrodenetleyici SWD üzerinden başarıyla sorgulandı:

* **ST-LINK S/N:** `07290A1C8118303030303032` | **Firmware:** `V2J48S7`
* **Ölçülen Gerilim:** `3.18 V`
* **Device ID:** `0x410` (`STM32F101/F102/F103 Medium-density`)
* **Çekirdek / Flash:** `ARM Cortex-M3` / `128 KBytes`

---

## 3. STM32CubeMX & STM32CubeIDE Yapılandırma Ayarları

Her iki projede de temel MCU, Debug ve Saat (Clock) ayarları aynı şekilde seçilmiştir:

### 3.1. Proje ve MCU Ayarları

| Parametre | Seçilen Değer |
| :--- | :--- |
| **MCU Parça Numarası** | `STM32F103C8Tx` (`STM32F103C8T6`, LQFP48) |
| **Toolchain / IDE** | `STM32CubeIDE` (GCC ARM Embedded) |
| **Firmware Paketi** | `STM32Cube FW_F1 V1.8.7` (HAL sürücüleri) |
| **Stack / Heap Boyutu** | `Stack = 0x400` (1 KB), `Heap = 0x200` (512 B) |

### 3.2. SYS (Debug ve Zaman Tabanı) Ayarları

| Ayar | Seçilen Değer | Neden Seçildi? |
| :--- | :--- | :--- |
| **Debug** | `Serial Wire` (`PA13`: SWDIO, `PA14`: SWCLK) | Varsayılan `No Debug` seçilirse CubeMX `HAL_MspInit()` içine `__HAL_AFIO_REMAP_SWJ_DISABLE()` yazar ve kart bir sonraki açılışta SWD'yi kilitler. `Serial Wire` seçilerek `__HAL_AFIO_REMAP_SWJ_NOJTAG()` üretilmesi ve SWD'nin hep açık kalması sağlandı. |
| **Timebase Source** | `SysTick` | `HAL_Delay()` ve zaman aşımı hesapları için 1 ms'lik sistem tik kesmesi üretir. |

### 3.3. RCC ve Saat Ağacı (Clock Configuration — 72 MHz)

Blue Pill kartında 8 MHz harici kristal bulunduğu için dahili 8 MHz HSI yerine harici HSE + PLL kullanılarak STM32F103'ün maksimum çalışma frekansı olan **72 MHz** elde edildi:

| Saat Birimi | Seçilen Değer / Formül | Oluşan Frekans |
| :--- | :--- | :---: |
| **HSE (High Speed External)** | `Crystal/Ceramic Resonator` (`PD0-OSC_IN`, `PD1-OSC_OUT`) | `8 MHz` |
| **HSE Prediv** | `/1` (`RCC_HSE_PREDIV_DIV1`) | `8 MHz` |
| **PLL Source & Multiplier** | `HSE × 9` (`RCC_PLLSOURCE_HSE`, `RCC_PLL_MUL9`) | **`72 MHz`** |
| **SYSCLK Source** | `PLLCLK` (`RCC_SYSCLKSOURCE_PLLCLK`) | **`72 MHz`** |
| **AHB (HCLK) Prescaler** | `/1` (`RCC_SYSCLK_DIV1`) | **`72 MHz`** |
| **APB1 (PCLK1) Prescaler** | `/2` (`RCC_HCLK_DIV2`) *(STM32F1 APB1 üst sınırı 36 MHz)* | **`36 MHz`** |
| **APB2 (PCLK2) Prescaler** | `/1` (`RCC_HCLK_DIV1`) | **`72 MHz`** |
| **Flash Latency** | `2 Wait States` (`FLASH_LATENCY_2`) *(48–72 MHz aralığı için zorunlu)* | — |

### 3.4. GPIO Pin Ayarları

| Pin | Etiket (`User Label`) | Kullanıldığı Proje | Mod | Pull-Up/Down | Başlangıç Seviyesi | Çıkış Hızı |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **`PC13`** | `LED_PC13` | Her iki proje | `GPIO_Output` (`Push-Pull`) | `GPIO_NOPULL` | `GPIO_PIN_SET` *(LED kapalı — Active-Low)* | `Low` |
| **`PA0`** | `BTN_PA0` | `Hafta1_Buton_LED` | `GPIO_Input` | `GPIO_PULLUP` | — *(Boştayken `HIGH`)* | — |
| **`PA13`** | — | Her iki proje | `SYS_JTMS-SWDIO` | — | — | — |
| **`PA14`** | — | Her iki proje | `SYS_JTCK-SWCLK` | — | — | — |
| **`PD0` / `PD1`** | — | Her iki proje | `RCC_OSC_IN` / `RCC_OSC_OUT` | — | — | — |

---

## 4. Oluşturulan Proje ve Dosya Yapısı

Projeler hem **STM32CubeIDE çalışma alanına** (`C:\Users\drayc\STM32CubeIDE\workspace_2.2.0\`) doğrudan içe aktarılmış ve derlenmiş olarak hem de **teslim klasörüne** (`...\otusat\Hafta1\`) kopyalanarak düzenlenmiştir.

### 4.1. Klasör Konumları

* **STM32CubeIDE Workspace:**
  * `C:\Users\drayc\STM32CubeIDE\workspace_2.2.0\Hafta1_LED_Blink\`
  * `C:\Users\drayc\STM32CubeIDE\workspace_2.2.0\Hafta1_Buton_LED\`
* **Teslim Klasörü (`otusat\Hafta1\`):**
  * `otusat\Hafta1\Hafta1_LED_Blink\` (`*.ioc`, `Inc/`, `Src/`, `Hafta1_LED_Blink.elf`)
  * `otusat\Hafta1\Hafta1_Buton_LED\` (`*.ioc`, `Inc/`, `Src/`, `Hafta1_Buton_LED.elf`)
  * `otusat\Hafta1\Hafta1_Raporu.md` ve `otusat\Hafta1\Hafta1_Teknik_Aciklama.md`

### 4.2. Proje Dosyalarının Görevleri

| Dosya / Klasör | Görevi |
| :--- | :--- |
| `*.ioc` | STM32CubeMX donanım, pin, clock ve proje ayarlarını saklayan yapılandırma dosyası. CubeIDE'de açılıp değiştirilebilir. |
| `Inc/main.h` | Pin makro tanımları (`LED_PC13_Pin`, `LED_PC13_GPIO_Port`, `BTN_PA0_Pin`, `BTN_PA0_GPIO_Port`) ve HAL başlık dahil etmeleri. |
| `Src/main.c` | Uygulama giriş noktası (`main()`), saat yapılandırması (`SystemClock_Config()`), GPIO başlatma (`MX_GPIO_Init()`) ve ana döngü (`while(1)`). |
| `Src/stm32f1xx_hal_msp.c` | Düşük seviye donanım başlatmaları (`HAL_MspInit()`: AFIO/PWR clock açma ve `__HAL_AFIO_REMAP_SWJ_NOJTAG()` ile SWD aktif tutma). |
| `Src/stm32f1xx_it.c` / `Inc/stm32f1xx_it.h` | Kesme vektör işleyicileri (ISR); `SysTick_Handler()` içerisinde `HAL_IncTick()` çağrılarak `HAL_Delay()` çalışır. |
| `Src/system_stm32f1xx.c` | CMSIS sistem başlatma (`SystemInit()`) ve `SystemCoreClock` değişkeni yönetimi. |
| `Inc/stm32f1xx_hal_conf.h` | Projede hangi HAL modüllerinin (GPIO, RCC, FLASH, PWR, CORTEX vb.) derleneceğini belirler. |
| `Drivers/` | ST'nin resmi CMSIS ve STM32F1xx HAL kütüphane kaynak dosyaları (`FW_F1 V1.8.7`). |
| `STM32CubeIDE/.project` & `.cproject` | Eclipse / STM32CubeIDE proje tanımı, derleyici bayrakları (`-mcpu=cortex-m3`, `-DUSE_HAL_DRIVER`, `-DSTM32F103xB`) ve bağlantı ayarları. |
| `STM32CubeIDE/STM32F103C8TX_FLASH.ld` | Linker script; kodun Flash başlangıcına (`0x08000000`), değişkenlerin RAM'e (`0x20000000`) nasıl yerleştirileceğini tanımlar. |
| `STM32CubeIDE/Debug/*.elf` | Derlenmiş ve sembol bilgisi içeren çalıştırılabilir makine kodu (karta yazılan dosya). |

---

## 5. Uygulama 1: LED Blink (`Hafta1_LED_Blink`)

### 5.1. Çalışma Mantığı

1. `HAL_Init()` ile Flash arayüzü ve 1 ms'lik `SysTick` zamanlayıcısı başlatılır, ardından `HAL_MspInit()` içinde SWD debug arayüzü açık tutulur.
2. `SystemClock_Config()` ile 8 MHz HSE kristalden PLL × 9 yapılarak 72 MHz sistem saatine geçilir.
3. `MX_GPIO_Init()` ile `GPIOC` port saati aktif edilir ve `PC13` (`LED_PC13`) Push-Pull çıkış olarak ayarlanır.
4. `while(1)` döngüsünde `HAL_GPIO_TogglePin()` ile `PC13` pininin durumu her **500 ms**'de bir terslenir. Ayrıca `blink_count` değişkeni her geçişte artırılarak STM32CubeIDE Live Expressions üzerinden izlenebilir.

### 5.2. Kodlar

**`Inc/main.h` (Pin Tanımları):**
```c
#define LED_PC13_Pin GPIO_PIN_13
#define LED_PC13_GPIO_Port GPIOC
```

**`Src/stm32f1xx_hal_msp.c` (`HAL_MspInit` — SWD Koruma):**
```c
void HAL_MspInit(void)
{
  __HAL_RCC_AFIO_CLK_ENABLE();
  __HAL_RCC_PWR_CLK_ENABLE();

  /* NOJTAG: JTAG-DP Disabled and SW-DP Enabled */
  __HAL_AFIO_REMAP_SWJ_NOJTAG();
}
```

**`Src/main.c` (Saat, GPIO ve Ana Döngü):**
```c
volatile uint32_t blink_count = 0;

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();

  while (1)
  {
    /* Blue Pill dahili PC13 LED'ini 500 ms aralikla yakip sondur (Active-Low) */
    HAL_GPIO_TogglePin(LED_PC13_GPIO_Port, LED_PC13_Pin);
    blink_count++;
    HAL_Delay(500);
  }
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                              | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* Active-Low LED baslangicta kapali (HIGH) */
  HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_SET);

  GPIO_InitStruct.Pin = LED_PC13_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PC13_GPIO_Port, &GPIO_InitStruct);
}
```

### 5.3. Derleme, Yükleme ve Test Sonucu

* **Derleme (STM32CubeIDE Headless Build):** **0 hata, 0 uyarı**
  * Debug: `text = 4704 B`, `data = 12 B`, `bss = 1572 B`
  * Release: `text = 2928 B`, `data = 12 B`, `bss = 1572 B`
* **Karta Yükleme (`STM32_Programmer_CLI`):** `Hafta1_LED_Blink.elf` (`4.61 KB`) `0x08000000` adresine yazıldı, `Download verified successfully` onayı alındı ve yazılım reseti atıldı.
* **Fiziksel Doğrulama:** Blue Pill üzerindeki `PC13` LED'inin 0,5 saniye aralıklarla kararlı şekilde yanıp söndüğü fiziksel olarak doğrulandı.

#### Canlı Çalışma Fotoğrafları ve Test Videosu

![Canlı çalışma düzeneği](medya/03_canli_calisma_duzenegi.jpeg)  
*Şekil 1: ST-Link V2 bilgisayara bağlıyken tam çalışma düzeneği — ST-Link durum LED'i, Blue Pill kırmızı güç LED'i (`PWR`) ve yazılım tarafından kontrol edilen yeşil `PC13` LED'i aktif.*

| `PC13` LED AÇIK (`GPIO_PIN_RESET` — Active-Low) | `PC13` LED KAPALI (`GPIO_PIN_SET` — Active-Low) |
| :---: | :---: |
| ![PC13 LED Açık](medya/04_pc13_led_acik.jpeg) | ![PC13 LED Kapalı](medya/05_pc13_led_kapali.jpeg) |
| *`Hafta1_LED_Blink` çalışırken `PC13` yeşil LED'inin yandığı an (500 ms).* | *`Hafta1_LED_Blink` çalışırken `PC13` yeşil LED'inin söndüğü an (500 ms).* |

* **Test Videosu:** [LED Yanıp Sönme Videosu (`led_blink_500ms.mp4` — GitHub)](https://github.com/AYceren11/OTUSAT-Ayse/blob/main/otusat%20yeni%20g%C3%B6revler/1.%20Hafta/medya/led_blink_500ms.mp4) — `PC13` LED'inin 500 ms periyotla canlı yanıp sönme kaydı.

---

## 6. Uygulama 2: Buton Okuma ile LED Kontrolü (`Hafta1_Buton_LED`)

### 6.1. Çalışma Mantığı

* `PA0` (`BTN_PA0`) pini dahili `GPIO_PULLUP` direnci ile giriş olarak yapılandırılır; buton basılı değilken pin `3.3V` (`GPIO_PIN_SET`), GND'ye çekildiğinde `0V` (`GPIO_PIN_RESET`) okunur.
* Ana döngüde önceki durum (`prev_btn_state`) ile anlık durum (`curr_btn_state`) karşılaştırılarak yalnızca **düşen kenar** (`SET → RESET`, yani basılma anı) yakalanır. Bu sayede buton basılı tutulsa bile LED sürekli titremez, her basışta yalnızca bir kez durum değiştirir.
* Mekanik buton kontak sıçramasından (bouncing) kaynaklı yanlış tetiklemeleri önlemek için **30 ms yazılımsal debounce** beklemesi yapılır ve pinin hâlâ `GPIO_PIN_RESET` olduğu doğrulanır.
* Onaylandığında `PC13` LED'i `HAL_GPIO_TogglePin()` ile terslenir, `led_is_on` (`1`: açık, `0`: kapalı) ve `button_press_count` değişkenleri güncellenir.

### 6.2. Kodlar

**`Inc/main.h` (Pin Tanımları):**
```c
#define LED_PC13_Pin GPIO_PIN_13
#define LED_PC13_GPIO_Port GPIOC
#define BTN_PA0_Pin GPIO_PIN_0
#define BTN_PA0_GPIO_Port GPIOA
```

**`Src/main.c` (`MX_GPIO_Init` ve Ana Döngü):**
```c
volatile uint32_t button_press_count = 0;
volatile uint8_t led_is_on = 0;

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();

  /* PA0 dahili Pull-Up ile basili degilken HIGH (GPIO_PIN_SET) okunur */
  GPIO_PinState prev_btn_state = GPIO_PIN_SET;

  while (1)
  {
    GPIO_PinState curr_btn_state = HAL_GPIO_ReadPin(BTN_PA0_GPIO_Port, BTN_PA0_Pin);

    /* Active-Low buton icin dusen kenar tespiti (HIGH -> LOW) */
    if (prev_btn_state == GPIO_PIN_SET && curr_btn_state == GPIO_PIN_RESET)
    {
      HAL_Delay(30); /* Yazilimsal debounce (kontak sicramasi onleme) */
      if (HAL_GPIO_ReadPin(BTN_PA0_GPIO_Port, BTN_PA0_Pin) == GPIO_PIN_RESET)
      {
        /* PC13 LED durumunu tersle (Active-Low: RESET = ACIK, SET = KAPALI) */
        HAL_GPIO_TogglePin(LED_PC13_GPIO_Port, LED_PC13_Pin);
        led_is_on = (HAL_GPIO_ReadPin(LED_PC13_GPIO_Port, LED_PC13_Pin) == GPIO_PIN_RESET) ? 1U : 0U;
        button_press_count++;
      }
    }

    prev_btn_state = curr_btn_state;
    HAL_Delay(5);
  }
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* PC13 LED baslangicta kapali */
  HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_SET);

  GPIO_InitStruct.Pin = LED_PC13_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PC13_GPIO_Port, &GPIO_InitStruct);

  /* PA0 dahili Pull-Up buton girisi */
  GPIO_InitStruct.Pin = BTN_PA0_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(BTN_PA0_GPIO_Port, &GPIO_InitStruct);
}
```

### 6.3. Derleme Sonucu

* **Derleme (STM32CubeIDE Headless Build):** **0 hata, 0 uyarı**
  * Debug: `text = 4860 B`, `data = 12 B`, `bss = 1580 B`
  * Release: `text = 3020 B`, `data = 12 B`, `bss = 1580 B`

---

## 7. Çalışma Sırasında Karşılaşılan Teknik Noktalar ve Çözümler

1. **SWD Kilidi Riski (`No_Debug` → `Serial Wire`):** STM32CubeMX ilk proje oluşturmada `SYS → Debug` ayarını varsayılan olarak `No Debug` bıraktığı için `stm32f1xx_hal_msp.c` dosyasında `__HAL_AFIO_REMAP_SWJ_DISABLE()` kodu üretildi. Karta yükleme öncesinde bu durum fark edilerek `.ioc` dosyalarında `Serial_Wire` (`PA13`/`PA14`) etkinleştirildi ve `__HAL_AFIO_REMAP_SWJ_NOJTAG()` ile SWD arayüzünün sürekli erişilebilir kalması garanti altına alındı.
2. **SWD Haberleşme Hızı:** Breadboard ve Dupont kablolar üzerinde `4000 KHz` SWD hızı zaman zaman bağlantı hatası verebilirken `950 KHz` hızda kararlı ve hatasız okuma/yazma sağlandı.
3. **BOOT Jumper Doğrulaması:** `BOOT0 = 0` ve `BOOT1 = 0` konumunun bu Blue Pill kartında Micro-USB tarafı olduğu hem fiziksel testle hem de LED'in Flash'tan çalışma gözlemiyle doğrulandı.
