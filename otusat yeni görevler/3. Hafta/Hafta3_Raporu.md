# OBC / COM Yazılım Geliştirme — 3. Hafta Uygulama ve Teknik Raporu

**Hazırlayan:** Ayşe — OBC / COM Yazılım Geliştirici  
**Kapsanan Görev:** 3. Hafta — SPI / I2C ve Sensör Haberleşmesi (`GÖREVLERİM.pdf`)  
**Rapor Tarihi:** 21 Aralık 2026  
**Hedef Donanım:** STM32F103C8T6 Blue Pill (ARM Cortex-M3, 128 KB Flash, 8 MHz HSE Kristal)  
**Sensörler:** BMP280 (`HW-611`, SPI1 — Chip ID `0x58`) & MPU-6050 / MPU-6500 (`GY-521`, I2C1 — `WHO_AM_I = 0x70`)  
**Seri Dönüştürücü & Programlayıcı:** Motorobit CP2102 USB-TTL (`COM8`, `115200 bps`) & ST-Link V2 (`FW: V2J48S7`)  
**Kullanılan Yazılımlar:** STM32CubeIDE 2.2.0, STM32CubeMX 6.18.1, STM32CubeProgrammer v2.23.0, STM32Cube FW_F1 V1.8.7 (HAL)  
**GitHub Deposu:** [https://github.com/AYceren11/OTUSAT-Ayse](https://github.com/AYceren11/OTUSAT-Ayse)  
**3. Hafta Klasörü (GitHub):** [OTUSAT-Ayse / otusat yeni görevler / 3. Hafta](https://github.com/AYceren11/OTUSAT-Ayse/tree/main/otusat%20yeni%20g%C3%B6revler/3.%20Hafta)

---

## 1. Özet

Bu çalışmada 3. hafta hedefleri kapsamında gömülü sistemlerde ve uydu uçuş bilgisayarlarında (OBC) en yaygın iki senkron haberleşme protokolü olan **SPI** ve **I2C** aynı **STM32F103C8T6 Blue Pill** üzerinde gerçek donanım sensörleriyle eş zamanlı çalıştırılmış ve okunan fiziksel büyüklükler **`USART1` + CP2102 USB-TTL (`COM8`)** üzerinden bilgisayara canlı telemetri satırları olarak aktarılmıştır:

1. **SPI1 Master ↔ BMP280 (`HW-611`):** 4 kablolu SPI (`Mode 0`, `1.125 MHz`, yazılımsal `PA4` Chip Select) ile sensörün Chip ID register'ı (`0xD0 → 0x58`) ve 24 baytlık fabrika kalibrasyon parametreleri (`0x88..0x9F`) okunmuş; Bosch datasheet kompanzasyon algoritması uygulanarak gerçek zamanlı **sıcaklık (`°C`)** ve **atmosferik basınç (`hPa`)** hesaplanmıştır.
2. **I2C1 Master ↔ MPU-6050 (`GY-521`):** `100 kHz` Standard Mode I2C (`PB6` SCL, `PB7` SDA) üzerinden `WHO_AM_I` (`0x75 → 0x70`) okunmuş, sensör uyku modundan çıkarılmış (`PWR_MGMT_1 = 0x00`) ve `0x3B` adresinden itibaren **14 baytlık toplu okuma (burst read)** ile 3 eksen ivmeölçer (`mg`), 3 eksen jiroskop (`0.1 °/s`) ve dahili sıcaklık verileri alınmıştır.
3. **USART1 (`115200 bps, 8N1`) ↔ CP2102 USB-TTL (`COM8`):** İki sensörden her döngüde okunan veriler okunaklı telemetri satırına biçimlendirilmiş (`snprintf`) ve bilgisayarda canlı seri monitör ile doğrulanmıştır.
4. **Görsel Durum Göstergesi (`PC13` LED):** Her iki sensör aktifse hızlı (`300 ms`), tek sensör aktifse yavaş (`1000 ms`), hiçbir sensör okunamazsa `2 s` periyotlu kısa uyarı flaşı (`60 ms`) üretecek şekilde tanılama mekanizması eklenmiştir.

Proje STM32CubeIDE ile **0 hata, 0 uyarı** ile derlenmiş, karta yüklenmiş ve `COM8` üzerinden canlı sensör verilerinin kesintisiz aktığı fiziksel olarak doğrulanmıştır.

---

## 2. SPI ile I2C Protokollerinin Karşılaştırması

| Özellik | SPI *(Serial Peripheral Interface)* | I2C *(Inter-Integrated Circuit)* |
| :--- | :--- | :--- |
| **Hat Sayısı** | En az **4 hat**: `SCK`, `MOSI`, `MISO`, `CS/SS` *(her yeni slave için +1 `CS` pini)* | **2 hat**: `SCL` (saat), `SDA` (çift yönlü veri) + ortak `GND` |
| **Haberleşme Yönü** | **Full-Duplex** *(aynı saat döngüsünde hem gönderme hem alma)* | **Half-Duplex** *(aynı anda ya yazma ya okuma)* |
| **Saat & Hız** | Çok yüksek hız (`1–50+ MHz`; bu projede `1.125 MHz`) | Standard `100 kHz`, Fast `400 kHz`, Fast+ `1 MHz` *(bu projede `100 kHz`)* |
| **Çoklu Cihaz Seçimi** | Donanımsal `CS` (Chip Select) pini `LOW` çekilerek seçilir | Her cihazın **7-bit / 10-bit yazılım adresi** vardır *(ör. `0x68` / `0x69`)* |
| **Çıkış Sürücüsü & Pull-Up** | Push-Pull çıkışlar; harici pull-up direnci gerekmez | **Open-Drain** hatlar; `SCL` ve `SDA` üzerinde `3.3V`'a pull-up direnci şarttır |
| **Onay (ACK/NACK)** | Protokol seviyesinde yerleşik ACK yoktur | Her bayt sonrası alıcı `ACK` / `NACK` biti üretir; cihaz varlığı doğrudan anlaşılır |
| **OBC / Uydu Kullanımı** | Yüksek hızlı bellekler (NOR Flash, SD kart), LoRa/RF alıcı-vericiler, hızlı basınç/IMU sensörleri | Çok sayıda düşük-orta hızlı sensör (IMU, manyetometre, güneş sensörü, güç izleme INA219, RTC) |
| **Bu Projedeki Uygulama** | `SPI1` (`PA4`–`PA7`) → **BMP280** (`0x58`) sıcaklık & basınç | `I2C1` (`PB6`–`PB7`) → **MPU-6050/6500** (`0x70`) ivme, jiroskop & sıcaklık |

---

## 3. Donanım Kurulumu ve Fiziksel Bağlantılar

Tüm sensörler breadboard'a doğrudan saplanmak yerine erkek–dişi ve erkek–erkek jumper kablolarla bağlanmıştır. Ortak toprak referansı (`GND`) için breadboard'un üst mavi `-` hattının **sağ yarısı** kullanılmış ve bu hat kırmızı bir köprü kablosuyla Blue Pill'in Micro-USB tarafındaki **1. `G` (`GND`)** pinine bağlanmıştır.

### 3.1. BMP280 (`HW-611`) → STM32 `SPI1` Bağlantıları (6 Kablo)

| Kablo Rengi | BMP280 (`HW-611`) Pini | STM32 Blue Pill Pini | İşlev |
| :--- | :--- | :--- | :--- |
| **Mor** | `VCC` | `3.3` *(Micro-USB tarafı)* | `3.3V` besleme *(5V bağlanmamalıdır)* |
| **Mavi** | `GND` | `G` *(Micro-USB tarafı 2. `G`)* | Toprak referansı |
| **Turuncu** | `CSB` | **`PA4`** (`BMP_CS`) | Yazılımsal SPI Chip Select *(Active-Low)* |
| **Yeşil** | `SCL` | **`PA5`** (`SPI1_SCK`) | SPI saat hattı (`1.125 MHz`) |
| **Gri** | `SDO` | **`PA6`** (`SPI1_MISO`) | Sensörden STM32'ye veri hattı |
| **Sarı** | `SDA` | **`PA7`** (`SPI1_MOSI`) | STM32'den sensöre veri hattı |

### 3.2. MPU-6050 (`GY-521`) → STM32 `I2C1` Bağlantıları (4 Kablo)

| Kablo Rengi | MPU-6050 Pini | STM32 Blue Pill / Breadboard | İşlev |
| :--- | :--- | :--- | :--- |
| **Beyaz** | `VCC` | `3.3` *(SWD / `PC13` tarafı)* | `3.3V` besleme |
| **Siyah** | `GND` | Breadboard üst mavi `-` hattı *(sağ yarı → Blue Pill 1. `G`)* | Ortak toprak referansı |
| **Kırmızı** | `SCL` | **`PB6`** (`I2C1_SCL`) | I2C saat hattı (`100 kHz`) |
| **Kahverengi** | `SDA` | **`PB7`** (`I2C1_SDA`) | I2C çift yönlü veri hattı |

> *Not:* `XDA`, `XCL`, `AD0` ve `INT` pinleri boş bırakılmıştır (`AD0` dahili olarak `LOW` çekili olduğundan 7-bit I2C adresi `0x68`'dir).

### 3.3. CP2102 USB-TTL → STM32 `USART1` Bağlantıları (3 Kablo)

| Kablo Rengi | CP2102 Pini | STM32 Blue Pill / Breadboard | İşlev |
| :--- | :--- | :--- | :--- |
| **Turuncu** | `RXD` | **`PA9`** (`USART1_TX`) | STM32 → Bilgisayar canlı telemetri *(çapraz)* |
| **Kırmızı** | `TXD` | **`PA10`** (`USART1_RX`) | Bilgisayar → STM32 alım hattı *(çapraz)* |
| **Kahverengi** | `GND` | Breadboard üst mavi `-` hattı *(sağ yarı → Blue Pill 1. `G`)* | Ortak toprak referansı *(şart)* |

> *Güç Güvenliği:* Sistem gücü zaten ST-Link V2 (`3.18 V`) üzerinden sağlandığından CP2102 üzerindeki **`+5V`**, **`3V3`** ve **`DTR`** pinleri çakışmayı önlemek amacıyla **bilinçli olarak boş** bırakılmıştır. Bilgisayarda tek USB portu bulunduğu için hem **ST-Link V2** hem **CP2102** bir **Type-C USB Hub** üzerinden aynı anda bağlanmıştır.

### 3.4. ST-Link V2 (SWD) ve BOOT Jumper Konumu

| Kablo Rengi | ST-Link V2 Pini | Blue Pill SWD Pini | İşlev |
| :--- | :--- | :--- | :--- |
| **Siyah** | `3.3V` (Pin 8) | `3V3` | `3.3V` besleme (`3.18 V` ölçüldü) |
| **Beyaz** | `SWDIO` (Pin 2) | `SWIO` | SWD çift yönlü veri |
| **Gri** | `SWCLK` (Pin 6) | `SWCLK` | SWD saat hattı |
| **Mor** | `GND` (Pin 3) | `GND` | Ortak toprak |

* **BOOT Jumper'ları:** Sarı `BOOT0` ve `BOOT1` jumper'ları **`0` (Micro-USB)** tarafındadır (Main Flash `0x08000000` başlatma).

### 3.5. Bağlantı ve Canlı Çalışma Fotoğrafları

| BMP280 (`HW-611`) — 6 Kablolu SPI Bağlantısı | MPU-6050 (`GY-521`) — 4 Kablolu I2C Bağlantısı |
| :---: | :---: |
| ![BMP280 SPI pin bağlantıları](medya/01_bmp280_spi_pinleri.jpeg) | ![MPU-6050 I2C pin bağlantıları](medya/02_mpu6050_i2c_pinleri.jpeg) |
| *Şekil 1: BMP280 üzerinde `Mor=VCC`, `Mavi=GND`, `Yeşil=SCL`, `Sarı=SDA`, `Turuncu=CSB`, `Gri=SDO` bağlantıları.* | *Şekil 2: MPU-6050 üzerinde `Beyaz=VCC`, `Siyah=GND`, `Kırmızı=SCL`, `Kahverengi=SDA` bağlantıları.* |

| Blue Pill Üzerinde `SPI1` + `I2C1` + `SWD` Pin Yerleşimi | CP2102 USB-TTL — 3 Kablolu `USART1` Bağlantısı |
| :---: | :---: |
| ![Blue Pill sensör pin bağlantıları](medya/03_bluepill_sensor_baglantisi.jpeg) | ![CP2102 USB-TTL bağlantıları](medya/04_cp2102_uart_pinleri.jpeg) |
| *Şekil 3: Blue Pill'de `PA4`–`PA7` (`SPI1`), `PB6`–`PB7` (`I2C1`), `3.3V`/`G` hatları ve `BOOT0=0 / BOOT1=0` konumu.* | *Şekil 4: CP2102 üzerinde yalnızca `Turuncu=RXD`, `Kırmızı=TXD`, `Kahverengi=GND` takılı (`DTR`, `+5V`, `3V3` boş).* |

![Canlı çalışma düzeneği — Type-C USB Hub, ST-Link V2, CP2102, Blue Pill, BMP280 ve MPU-6050](medya/05_canli_calisma_duzenegi.jpeg)  
*Şekil 5: Type-C USB Hub üzerinden bilgisayara bağlı ST-Link V2 ve CP2102 (`COM8`), güç LED'leri aktif Blue Pill ve MPU-6050 ile birlikte BMP280'in eş zamanlı canlı çalışma düzeneği.*

---

## 4. STM32CubeMX & STM32CubeIDE Yapılandırma Ayarları

### 4.1. Sistem, Debug ve 72 MHz Saat Ağacı

| Parametre | Seçilen Değer |
| :--- | :--- |
| **MCU / Paket / FW** | `STM32F103C8Tx` (`LQFP48`), `STM32CubeIDE 2.2.0`, `STM32Cube FW_F1 V1.8.7` |
| **SYS → Debug** | `Serial Wire` (`PA13` SWDIO, `PA14` SWCLK → `__HAL_AFIO_REMAP_SWJ_NOJTAG()`) |
| **SYS → Timebase** | `SysTick` (`1 ms`) |
| **RCC → Clock Tree** | `8 MHz HSE` → `PLL × 9` → **`SYSCLK = 72 MHz`**, `HCLK = 72 MHz`, `APB1 = 36 MHz`, `APB2 = 72 MHz`, `FLASH_LATENCY_2` |

### 4.2. Çevre Birimleri (`SPI1`, `I2C1`, `USART1`) ve GPIO Ayarları

| Çevre Birimi / Pin | Parametreler |
| :--- | :--- |
| **`SPI1` (BMP280)** | `Full-Duplex Master`, `8-bit`, `MSB First`, **`Mode 0` (`CPOL = Low`, `CPHA = 1 Edge`)**, `NSS = Software`, `Prescaler = 64` (`72 MHz / 64 = 1.125 MHz`), `PA5` (`SCK`), `PA6` (`MISO`), `PA7` (`MOSI`) |
| **`PA4` (`BMP_CS`)** | `GPIO_Output` (`Push-Pull`), `NoPull`, başlangıç seviyesi `GPIO_PIN_SET` *(seçili değil)* |
| **`I2C1` (MPU-6050)** | `I2C Standard Mode`, `ClockSpeed = 100 kHz`, `7-bit Addressing`, `DutyCycle = 2`, `PB6` (`SCL`), `PB7` (`SDA`) |
| **`USART1` (CP2102)** | `Asynchronous`, `115200 Bits/s`, `8 Bits`, `Parity = None`, `1 Stop Bit` (`8N1`), `TX/RX`, `PA9` (`TX`), `PA10` (`RX`) |
| **`PC13` (`LED_PC13`)** | `GPIO_Output` (`Push-Pull`), başlangıç `GPIO_PIN_SET` *(Active-Low dahili LED kapalı)* |

---

## 5. Proje ve Dosya Yapısı

Proje **STM32CubeIDE workspace** (`C:\Users\drayc\STM32CubeIDE\workspace_2.2.0\Hafta3_SPI_I2C_UART_Sensor\`) içinde oluşturulup derlenmiş, ayrıca çalışma klasörüne (`otusat\Hafta3\`) ve GitHub'a (`otusat yeni görevler/3. Hafta/`) eklenmiştir:

| Dosya / Klasör | Görevi |
| :--- | :--- |
| `Hafta3_SPI_I2C_UART_Sensor/` | STM32CubeIDE projesi (`.ioc`, `Inc/`, `Src/`, `Hafta3_SPI_I2C_UART_Sensor.elf`) |
| `Src/main.c` | `SPI1`, `I2C1`, `USART1` init fonksiyonları; BMP280 SPI sürücüsü, MPU-6050 I2C sürücüsü ve canlı telemetri döngüsü |
| `Src/stm32f1xx_hal_msp.c` | `SPI1`, `I2C1` ve `USART1` saat etkinleştirme ve AF pin yapılandırmaları (`HAL_SPI/I2C/UART_MspInit`) |
| `seri_port_ciktisi.txt` | CP2102 (`COM8`, `115200 bps`) üzerinden gerçek zamanlı kaydedilmiş 15 satırlık canlı sensör çıktısı |
| `canli_seri_monitor.ps1` & `CANLI_SERI_MONITOR_AC.bat` | Harici seri terminal gerektirmeden `COM8` canlı çıktısını doğrudan pencerede izlemek için PowerShell monitör betiği |
| `medya/` | 5 adet bağlantı/kurulum fotoğrafı (`01`–`05`) ve 2 adet doğrulama videosu (`sensor_baglantisi_video.mp4`, `canli_seri_veri_video.mp4`) |

---

## 6. Yazılım Mimarisi ve Kod İncelemesi (`Src/main.c`)

### 6.1. BMP280 SPI1 Sürücüsü (Full-Duplex Okuma/Yazma ve Kompanzasyon)

BMP280 SPI protokolünde okuma için register adresinin en anlamlı biti `1` (`reg | 0x80`), yazma için `0` (`reg & 0x7F`) yapılır. Ayrık `Transmit` + `Receive` çağrılarında RX tamponunda artık bayt kalmasını önlemek için tüm SPI işlemleri tekil **`HAL_SPI_TransmitReceive()`** ile full-duplex gerçekleştirilmiştir:

```c
static HAL_StatusTypeDef BMP280_SPI_ReadRegs(uint8_t reg, uint8_t *buf, uint16_t len)
{
  uint8_t tx[32] = {0};
  uint8_t rx[32] = {0};
  HAL_StatusTypeDef st;

  if (len + 1U > sizeof(tx)) { return HAL_ERROR; }

  tx[0] = (uint8_t)(reg | 0x80U); /* SPI okuma: MSB = 1 */
  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_RESET);
  st = HAL_SPI_TransmitReceive(&hspi1, tx, rx, (uint16_t)(len + 1U), 100);
  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_SET);

  if (st == HAL_OK) { memcpy(buf, &rx[1], len); }
  return st;
}

static HAL_StatusTypeDef BMP280_SPI_WriteReg(uint8_t reg, uint8_t val)
{
  uint8_t tx[2] = { (uint8_t)(reg & 0x7FU), val }; /* SPI yazma: MSB = 0 */
  uint8_t rx[2] = { 0, 0 };
  HAL_StatusTypeDef st;

  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_RESET);
  st = HAL_SPI_TransmitReceive(&hspi1, tx, rx, 2, 100);
  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_SET);
  return st;
}
```

Başlatma aşamasında (`BMP280_Init`) sensöre kısa bir `CSB` düşen kenar darbesi verilerek SPI modu kilitlenir, `0xD0` Chip ID doğrulanır (`0x58` veya `0x60`), `0x88..0x9F` adreslerinden 24 baytlık fabrika kalibrasyon katsayıları (`dig_T1..T3`, `dig_P1..P9`) okunur ve sensör `CONFIG = 0x40` (125 ms standby), `CTRL_MEAS = 0x27` (Normal mod, sıcaklık ×1, basınç ×1) ile çalışmaya alınır. `BMP280_ReadMeasurements()` fonksiyonu `0xF7` adresinden 6 ham baytı okuyup 20-bit `adc_P` ve `adc_T` değerlerini Bosch datasheet 32/64-bit tam sayı kompanzasyon formülleriyle `0.01 °C` ve `Pa` birimlerine dönüştürür.

### 6.2. MPU-6050 I2C1 Sürücüsü (`BUSY` Koruması ve 14 Bayt Toplu Okuma)

STM32F1 serisinde bilinen I2C `BUSY` bayrağı takılmasına karşı başlatma öncesinde çevre birimi sıfırlama kontrolü eklenmiş, ardından `0x68` / `0x69` adreslerinde `WHO_AM_I` (`0x75`) yoklanıp sensör uyku modundan çıkarılmıştır (`PWR_MGMT_1 = 0x00`, `±2g` ivme, `±250 °/s` jiroskop):

```c
static uint8_t MPU6050_Init(void)
{
  uint8_t who_am_i = 0;

  /* STM32F1 I2C BUSY bayragi takiliysa temizle */
  if (__HAL_I2C_GET_FLAG(&hi2c1, I2C_FLAG_BUSY))
  {
    __HAL_RCC_I2C1_FORCE_RESET();
    HAL_Delay(2);
    __HAL_RCC_I2C1_RELEASE_RESET();
    HAL_I2C_Init(&hi2c1);
  }

  if (HAL_I2C_Mem_Read(&hi2c1, MPU6050_ADDR_LOW, MPU6050_REG_WHO_AM_I,
                       I2C_MEMADD_SIZE_8BIT, &who_am_i, 1, 100) == HAL_OK)
    mpu_dev_addr = MPU6050_ADDR_LOW;
  else if (HAL_I2C_Mem_Read(&hi2c1, MPU6050_ADDR_HIGH, MPU6050_REG_WHO_AM_I,
                            I2C_MEMADD_SIZE_8BIT, &who_am_i, 1, 100) == HAL_OK)
    mpu_dev_addr = MPU6050_ADDR_HIGH;
  else
    return 0U;

  g_sensor.mpu_id = who_am_i;
  if (who_am_i == 0x00U || who_am_i == 0xFFU) { return 0U; }

  uint8_t zero = 0x00U;
  HAL_I2C_Mem_Write(&hi2c1, mpu_dev_addr, MPU6050_REG_PWR_MGMT_1, I2C_MEMADD_SIZE_8BIT, &zero, 1, 100);
  HAL_Delay(10);
  HAL_I2C_Mem_Write(&hi2c1, mpu_dev_addr, MPU6050_REG_ACCEL_CFG,  I2C_MEMADD_SIZE_8BIT, &zero, 1, 100);
  HAL_I2C_Mem_Write(&hi2c1, mpu_dev_addr, MPU6050_REG_GYRO_CFG,   I2C_MEMADD_SIZE_8BIT, &zero, 1, 100);
  return 1U;
}

static uint8_t MPU6050_ReadMeasurements(void)
{
  uint8_t raw[14] = {0};
  if (HAL_I2C_Mem_Read(&hi2c1, mpu_dev_addr, MPU6050_REG_ACCEL_XOUT,
                       I2C_MEMADD_SIZE_8BIT, raw, 14, 100) != HAL_OK)
    return 0U;

  int16_t ax = (int16_t)((raw[0]  << 8) | raw[1]);
  int16_t ay = (int16_t)((raw[2]  << 8) | raw[3]);
  int16_t az = (int16_t)((raw[4]  << 8) | raw[5]);
  int16_t tr = (int16_t)((raw[6]  << 8) | raw[7]);
  int16_t gx = (int16_t)((raw[8]  << 8) | raw[9]);
  int16_t gy = (int16_t)((raw[10] << 8) | raw[11]);
  int16_t gz = (int16_t)((raw[12] << 8) | raw[13]);

  g_sensor.mpu_ax_mg       = ((int32_t)ax * 1000) / 16384;
  g_sensor.mpu_ay_mg       = ((int32_t)ay * 1000) / 16384;
  g_sensor.mpu_az_mg       = ((int32_t)az * 1000) / 16384;
  g_sensor.mpu_temp_c_x100 = ((int32_t)tr * 100) / 340 + 3653;
  g_sensor.mpu_gx_dps10    = ((int32_t)gx * 10) / 131;
  g_sensor.mpu_gy_dps10    = ((int32_t)gy * 10) / 131;
  g_sensor.mpu_gz_dps10    = ((int32_t)gz * 10) / 131;
  return 1U;
}
```

### 6.3. Ana Döngü, UART Telemetri Biçimlendirmesi ve `PC13` LED Tanılaması

Floating-point `printf` kütüphanesinin flash maliyeti oluşturmaması için tüm ondalık gösterimler tam sayı bölme/mod işlemleriyle biçimlendirilmiş ve her `300 ms`'de bir `USART1` üzerinden gönderilmiştir:

```c
int len = snprintf(g_uart_line, sizeof(g_uart_line),
    "[#%lu] BMP280(SPI,0x%02X) T=%s%ld.%02ldC P=%lu.%02luhPa | "
    "MPU6050(I2C,0x%02X) Ax=%ld Ay=%ld Az=%ldmg Gx=%ld Gy=%ld Gz=%ld T=%s%ld.%02ldC\r\n",
    (unsigned long)g_sensor.sample_count, g_sensor.bmp_id,
    (bt < 0) ? "-" : "", (long)(bt_abs / 100), (long)(bt_abs % 100),
    (unsigned long)(g_sensor.bmp_press_pa / 100U), (unsigned long)(g_sensor.bmp_press_pa % 100U),
    g_sensor.mpu_id,
    (long)g_sensor.mpu_ax_mg, (long)g_sensor.mpu_ay_mg, (long)g_sensor.mpu_az_mg,
    (long)g_sensor.mpu_gx_dps10, (long)g_sensor.mpu_gy_dps10, (long)g_sensor.mpu_gz_dps10,
    (mt < 0) ? "-" : "", (long)(mt_abs / 100), (long)(mt_abs % 100));

if (len > 0 && HAL_UART_Transmit(&huart1, (uint8_t *)g_uart_line, (uint16_t)len, 100) == HAL_OK)
{
  g_sensor.uart_tx_count++;
}

if (g_sensor.bmp_ok && g_sensor.mpu_ok)
{
  HAL_GPIO_TogglePin(LED_PC13_GPIO_Port, LED_PC13_Pin);
  HAL_Delay(300); /* Iki sensor de aktif -> hizli yanip sonme */
}
```

---

## 7. Derleme, Yükleme ve Canlı Seri Port (`COM8`) Test Sonuçları

### 7.1. Derleme ve Flash Doğrulaması

| Metrik | `Hafta3_SPI_I2C_UART_Sensor` (Debug) |
| :--- | :--- |
| **Derleyici Sonucu** | **0 hata, 0 uyarı** (`arm-none-eabi-gcc`) |
| **Bellek Kullanımı** | `text = 19856 B`, `data = 96 B`, `bss = 2400 B` *(Toplam: `22352 B`)* |
| **Yükleme (SWD)** | `STM32_Programmer_CLI` (`freq=950`, `0x08000000`, `19.48 KB`) — **Download verified successfully** |
| **Donanım LED Durumu** | `PC13` LED'i **300 ms** hızlı yanıp sönme → her iki sensör (`BMP280` + `MPU-6050`) sağlıklı |

### 7.2. CP2102 Sürücü Kurulumu ve Canlı `COM8` Çıktısı

Motorobit CP2102 modülü için resmi **Silicon Labs CP210x Universal Windows Driver (`silabser.inf`)** kurulmuş ve Aygıt Yöneticisi'nde `Silicon Labs CP210x USB to UART Bridge (COM8)` (`Status: OK`) olarak aktifleşmiştir. `COM8` (`115200 bps, 8N1`) üzerinden kaydedilen gerçek canlı çıktı (`seri_port_ciktisi.txt`):

```text
[#1906] BMP280(SPI,0x58) T=27.17C P=907.72hPa | MPU6050(I2C,0x70) Ax=-13 Ay=382 Az=-930mg Gx=40 Gy=69 Gz=-13 T=43.30C
[#1907] BMP280(SPI,0x58) T=27.17C P=907.76hPa | MPU6050(I2C,0x70) Ax=-11 Ay=384 Az=-937mg Gx=39 Gy=74 Gz=-14 T=43.11C
[#1908] BMP280(SPI,0x58) T=27.16C P=907.75hPa | MPU6050(I2C,0x70) Ax=-9 Ay=384 Az=-936mg Gx=40 Gy=72 Gz=-14 T=43.25C
[#1909] BMP280(SPI,0x58) T=27.18C P=907.78hPa | MPU6050(I2C,0x70) Ax=-8 Ay=385 Az=-935mg Gx=40 Gy=74 Gz=-12 T=43.25C
[#1910] BMP280(SPI,0x58) T=27.17C P=907.80hPa | MPU6050(I2C,0x70) Ax=-10 Ay=385 Az=-929mg Gx=42 Gy=75 Gz=-13 T=43.11C
[#1911] BMP280(SPI,0x58) T=27.17C P=907.76hPa | MPU6050(I2C,0x70) Ax=-8 Ay=385 Az=-932mg Gx=39 Gy=71 Gz=-15 T=43.11C
[#1912] BMP280(SPI,0x58) T=27.18C P=907.78hPa | MPU6050(I2C,0x70) Ax=-11 Ay=384 Az=-931mg Gx=41 Gy=72 Gz=-14 T=43.35C
[#1913] BMP280(SPI,0x58) T=27.16C P=907.75hPa | MPU6050(I2C,0x70) Ax=-12 Ay=388 Az=-930mg Gx=41 Gy=75 Gz=-12 T=43.25C
[#1914] BMP280(SPI,0x58) T=27.17C P=907.77hPa | MPU6050(I2C,0x70) Ax=-10 Ay=388 Az=-932mg Gx=41 Gy=74 Gz=-12 T=43.25C
[#1915] BMP280(SPI,0x58) T=27.17C P=907.76hPa | MPU6050(I2C,0x70) Ax=-11 Ay=382 Az=-932mg Gx=39 Gy=75 Gz=-10 T=43.11C
```

### 7.3. Fiziksel Ölçüm Doğrulaması ve Mühendislik Bulguları

* **BMP280 (`SPI1`, Chip ID `0x58`):** Okunan **`27.17 °C`** oda sıcaklığı ve **`907.76 hPa`** atmosfer basıncı, Ankara'nın (~900 m rakım) standart atmosferik basıncı ile birebir örtüşmektedir.
* **İvmeölçer Yerçekimi Doğrulaması:** Okunan 3 eksen bileşenlerinin bileşkesi `√((-10)² + 385² + (-932)²) ≈ 1008 mg ≈ 1.00 g` olup sensörün kablo gerilimi altında ~22° eğimli sabit duruşuyla fiziksel olarak tamamen tutarlıdır.
* **`WHO_AM_I = 0x70` Çip Bulgusu (`MPU-6500`):** Kullanılan `GY-521` kartının üzerindeki entegrenin `WHO_AM_I` değeri `0x68` yerine **`0x70`** dönmüştür; bu değer entegrenin MPU-6050 ile pin ve register uyumlu **`MPU-6500`** çekirdeği olduğunu gösterir. MPU-6500'ün dahili sıcaklık formülündeki ofset değeri `21.0 °C` iken (MPU-6050'de `36.53 °C`), kodda MPU-6050 formülü (`+36.53`) uygulandığı için `43.1 °C` görüntülenmektedir; `15.53 °C` ofset farkı düşüldüğünde **`43.1 - 15.5 ≈ 27.6 °C`** elde edilerek BMP280'in ölçtüğü `27.17 °C` ile tam uyum sağlanmaktadır.

### 7.4. Video Kayıtları

* **Sensör Bağlantıları ve Durum LED'i Doğrulama Videosu:** [`medya/sensor_baglantisi_video.mp4`](https://github.com/AYceren11/OTUSAT-Ayse/blob/main/otusat%20yeni%20g%C3%B6revler/3.%20Hafta/medya/sensor_baglantisi_video.mp4)
* **Canlı Seri Port (`COM8`) Telemetri Akışı Videosu:** [`medya/canli_seri_veri_video.mp4`](https://github.com/AYceren11/OTUSAT-Ayse/blob/main/otusat%20yeni%20g%C3%B6revler/3.%20Hafta/medya/canli_seri_veri_video.mp4)

---

## 8. Karşılaşılan Teknik Sorunlar ve Çözümler

1. **SPI1 Ayrık `Transmit`/`Receive` RX Bayt Kayması:** İlk testte `HAL_SPI_Transmit` ardından `HAL_SPI_Receive` kullanıldığında RX veri register'ında önceki işlemden kalan bayt nedeniyle Chip ID okunamadı. Tüm BMP280 SPI işlemleri tekil **`HAL_SPI_TransmitReceive()`** (full-duplex) yapısına geçirilip başlangıçta `CSB` düşen kenar darbesi eklenerek sorun tamamen çözüldü.
2. **STM32F1 `I2C1` `BUSY` Bayrağı Takılması:** Başlangıç anında I2C hattının `BUSY` durumunda kalması ihtimaline karşı `MPU6050_Init()` içine `__HAL_I2C_GET_FLAG(&hi2c1, I2C_FLAG_BUSY)` kontrolü ve `__HAL_RCC_I2C1_FORCE_RESET()` / `HAL_I2C_Init()` kurtarma dizisi eklendi.
3. **Lehimsiz `G` Pini ve Breadboard Bölünmüş Güç Hattı:** Blue Pill kartının `PC13` tarafındaki `G` pininde lehim temassızlığı olduğu için MPU-6050 güç LED'i başlangıçta yanmadı. Ortak toprak hattı breadboard'un üst mavi `-` hattına taşındı; ancak bu hattın orta noktadan ikiye bölünmüş olduğu fark edilerek MPU-6050 siyah `GND` kablosu sağ yarıdaki CP2102 ve Blue Pill `GND` köprüsünün yanına alındı ve tüm sistem kararlı şekilde çalıştı.
4. **Klon STM32 (`CPUID 0x412FC230`) Üzerinde Canlı Veri İzleme:** Bu kart üzerindeki klon MCU, SWD canlı bellek okumalarında duraklama/reset davranışına girdiği için canlı telemetri izleme süreci donanımsal **`USART1` + CP2102 USB-TTL (`COM8`)** hattına taşınarak gerçek uçuş bilgisayarı (OBC) haberleşme mimarisine uygun biçimde çözüldü.
5. **CP2102 Windows Sürücü Eksikliği (`Code 28`):** CP2102 ilk takıldığında COM portu oluşmadı; resmi Silicon Labs `CP210x_Universal_Windows_Driver` (`silabser.inf`) sisteme kurularak `COM8` aktif hale getirildi ve tek tıkla açılabilen `CANLI_SERI_MONITOR_AC.bat` monitörü oluşturuldu.
