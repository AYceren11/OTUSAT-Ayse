/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : OTUSAT Hafta 4 - OBC Uydu Verici (BMP280 SPI1 + MPU6050 I2C1
  *                   + 39B Binary Telemetry CRC-16-CCITT -> AS32-TTL-100 LoRa USART1)
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <math.h>
#include <string.h>
#include "telemetry_packet.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct {
  uint16_t dig_T1;
  int16_t  dig_T2;
  int16_t  dig_T3;
  uint16_t dig_P1;
  int16_t  dig_P2;
  int16_t  dig_P3;
  int16_t  dig_P4;
  int16_t  dig_P5;
  int16_t  dig_P6;
  int16_t  dig_P7;
  int16_t  dig_P8;
  int16_t  dig_P9;
  int32_t  t_fine;
} BMP280_Calib_t;

typedef struct {
  uint32_t tx_count;
  uint8_t  bmp_id;
  uint8_t  bmp_ok;
  uint8_t  mpu_id;
  uint8_t  mpu_ok;
  float    bmp_temp_c;
  float    bmp_press_hpa;
  float    roll_deg;
  float    pitch_deg;
  float    yaw_deg;
  float    mpu_temp_c;
  uint16_t last_crc;
} ObcState_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define BMP280_REG_ID          0xD0U
#define BMP280_REG_RESET       0xE0U
#define BMP280_REG_CTRL_MEAS   0xF4U
#define BMP280_REG_CONFIG      0xF5U
#define BMP280_REG_PRESS_MSB   0xF7U
#define BMP280_REG_CALIB00     0x88U

#define MPU6050_ADDR_LOW       (0x68U << 1)
#define MPU6050_ADDR_HIGH      (0x69U << 1)
#define MPU6050_REG_WHO_AM_I   0x75U
#define MPU6050_REG_PWR_MGMT_1 0x6BU
#define MPU6050_REG_GYRO_CFG   0x1BU
#define MPU6050_REG_ACCEL_CFG  0x1CU
#define MPU6050_REG_ACCEL_XOUT 0x3BU

#define RAD_TO_DEG             57.2957795f
#define TX_PERIOD_MS           1000U
/* USER CODE END PD */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;
SPI_HandleTypeDef hspi1;
UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
BMP280_Calib_t bmp_cal = {0};
volatile ObcState_t g_obc = {0};
uint16_t mpu_dev_addr = MPU6050_ADDR_LOW;
TelemetryPacket_t g_tx_pkt = {0};
uint8_t g_tx_frame[TELEMETRY_PACKET_SIZE] = {0};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */
static HAL_StatusTypeDef BMP280_SPI_ReadRegs(uint8_t reg, uint8_t *buf, uint16_t len);
static HAL_StatusTypeDef BMP280_SPI_WriteReg(uint8_t reg, uint8_t val);
static uint8_t BMP280_Init(void);
static uint8_t BMP280_ReadMeasurements(float *temp_c, float *press_hpa);
static uint8_t MPU6050_Init(void);
static uint8_t MPU6050_ReadAttitude(float dt_sec);
/* USER CODE END PFP */

int main(void)
{
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_I2C1_Init();
  MX_USART1_UART_Init();

  /* USER CODE BEGIN 2 */
  /* Sensorler ve AS32-TTL-100 LoRa acilis oturma suresi */
  HAL_Delay(250);

  /* Eger 1. LoRa Mode 3 (MD0=1, MD1=1) konumundaysa otomatik 433MHz/9600/Seffaf Mod (C0 00 00 1A 17 44) yaz */
  {
    uint8_t cmd_read[3] = {0xC1U, 0xC1U, 0xC1U};
    uint8_t resp[6] = {0};
    HAL_UART_Transmit(&huart1, cmd_read, 3, 100);
    if (HAL_UART_Receive(&huart1, resp, 6, 300) == HAL_OK && resp[0] == 0xC0U)
    {
      uint8_t cmd_cfg[6] = {0xC0U, 0x00U, 0x00U, 0x1AU, 0x17U, 0x44U};
      HAL_UART_Transmit(&huart1, cmd_cfg, 6, 100);
      HAL_Delay(150);
      for (int k = 0; k < 10; k++)
      {
        HAL_GPIO_TogglePin(LED_PC13_GPIO_Port, LED_PC13_Pin);
        HAL_Delay(60);
      }
      HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_SET);
    }
  }

  g_obc.bmp_ok = BMP280_Init();
  g_obc.mpu_ok = MPU6050_Init();

  uint32_t last_tick = HAL_GetTick();
  /* USER CODE END 2 */

  while (1)
  {
    uint32_t now = HAL_GetTick();
    float dt_sec = (float)(now - last_tick) / 1000.0f;
    if (dt_sec <= 0.0f || dt_sec > 5.0f) { dt_sec = 1.0f; }
    last_tick = now;

    /* 1) SPI1: BMP280 sicaklik ve basinc okuma */
    if (g_obc.bmp_ok)
    {
      float t_c = 0.0f;
      float p_hpa = 0.0f;
      if (BMP280_ReadMeasurements(&t_c, &p_hpa))
      {
        g_obc.bmp_temp_c = t_c;
        g_obc.bmp_press_hpa = p_hpa;
      }
    }

    /* 2) I2C1: MPU-6050/6500 yonelim (Roll/Pitch/Yaw) okuma */
    if (g_obc.mpu_ok)
    {
      MPU6050_ReadAttitude(dt_sec);
    }

    /* 3) Gercek OTUSAT 39-Bayt Binary Telemetry Paketini doldur ve CRC-16-CCITT hesapla */
    telemetry_packet_init(&g_tx_pkt);
    g_tx_pkt.timestamp_ms    = now;
    g_tx_pkt.temperature     = g_obc.bmp_ok ? g_obc.bmp_temp_c : g_obc.mpu_temp_c;
    g_tx_pkt.pressure        = g_obc.bmp_press_hpa;
    g_tx_pkt.battery_voltage = 3.30f; /* OBC 3.3V nominal besleme hatti */
    g_tx_pkt.battery_current = 0.12f; /* OBC + sensor + LoRa nominal akim tahmini */
    g_tx_pkt.attitude_roll   = g_obc.roll_deg;
    g_tx_pkt.attitude_pitch  = g_obc.pitch_deg;
    g_tx_pkt.attitude_yaw    = g_obc.yaw_deg;
    g_tx_pkt.mode            = (g_obc.bmp_ok && g_obc.mpu_ok) ? SATELLITE_MODE_NOMINAL : SATELLITE_MODE_SAFE;
    g_tx_pkt.adcs_status     = g_obc.mpu_ok ? ADCS_STATUS_ENABLED : ADCS_STATUS_DISABLED;
    g_tx_pkt.camera_status   = CAMERA_STATUS_OFF;

    if (telemetry_serialize(&g_tx_pkt, g_tx_frame, sizeof(g_tx_frame)) == 0)
    {
      g_obc.last_crc = g_tx_pkt.checksum;

      /* 4) 39 baytlik paketi USART1 (9600 bps, 8N1) -> AS32-TTL-100 LoRa ile havadan gonder */
      if (HAL_UART_Transmit(&huart1, g_tx_frame, TELEMETRY_PACKET_SIZE, 200) == HAL_OK)
      {
        g_obc.tx_count++;

        /* Her basarili LoRa paket gonderiminde PC13 LED kisa onay flasi */
        HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_RESET);
        HAL_Delay((g_obc.bmp_ok && g_obc.mpu_ok) ? 100U : 400U);
        HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_SET);
      }
    }

    /* 1 Hz paket periyodu (2.4 kbps LoRa hava hizinda guvenli iletim araligi) */
    uint32_t elapsed = HAL_GetTick() - now;
    if (elapsed < TX_PERIOD_MS)
    {
      HAL_Delay(TX_PERIOD_MS - elapsed);
    }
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

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_I2C1_Init(void)
{
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_SPI1_Init(void)
{
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_64;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_USART1_UART_Init(void)
{
  /* AS32-TTL-100 LoRa Fabrika Varsayilani: 9600 bps, 8N1, 433 MHz, Seffaf Mod */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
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
  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_SET);

  GPIO_InitStruct.Pin = LED_PC13_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PC13_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = BMP_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(BMP_CS_GPIO_Port, &GPIO_InitStruct);
}

/* USER CODE BEGIN 4 */
static HAL_StatusTypeDef BMP280_SPI_ReadRegs(uint8_t reg, uint8_t *buf, uint16_t len)
{
  uint8_t tx[32] = {0};
  uint8_t rx[32] = {0};
  HAL_StatusTypeDef st;

  if (len + 1U > sizeof(tx)) { return HAL_ERROR; }

  tx[0] = (uint8_t)(reg | 0x80U);
  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_RESET);
  st = HAL_SPI_TransmitReceive(&hspi1, tx, rx, (uint16_t)(len + 1U), 100);
  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_SET);

  if (st == HAL_OK) { memcpy(buf, &rx[1], len); }
  return st;
}

static HAL_StatusTypeDef BMP280_SPI_WriteReg(uint8_t reg, uint8_t val)
{
  uint8_t tx[2] = { (uint8_t)(reg & 0x7FU), val };
  uint8_t rx[2] = { 0, 0 };
  HAL_StatusTypeDef st;

  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_RESET);
  st = HAL_SPI_TransmitReceive(&hspi1, tx, rx, 2, 100);
  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_SET);
  return st;
}

static uint8_t BMP280_Init(void)
{
  uint8_t id = 0;
  uint8_t cal[24] = {0};

  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_RESET);
  HAL_Delay(2);
  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_SET);
  HAL_Delay(5);

  if (BMP280_SPI_ReadRegs(BMP280_REG_ID, &id, 1) != HAL_OK) { return 0U; }
  g_obc.bmp_id = id;
  if (id != 0x58U && id != 0x60U)
  {
    BMP280_SPI_WriteReg(BMP280_REG_RESET, 0xB6U);
    HAL_Delay(10);
    if (BMP280_SPI_ReadRegs(BMP280_REG_ID, &id, 1) != HAL_OK) { return 0U; }
    g_obc.bmp_id = id;
    if (id != 0x58U && id != 0x60U) { return 0U; }
  }

  if (BMP280_SPI_ReadRegs(BMP280_REG_CALIB00, cal, 24) != HAL_OK) { return 0U; }

  bmp_cal.dig_T1 = (uint16_t)(cal[0]  | (cal[1]  << 8));
  bmp_cal.dig_T2 = (int16_t) (cal[2]  | (cal[3]  << 8));
  bmp_cal.dig_T3 = (int16_t) (cal[4]  | (cal[5]  << 8));
  bmp_cal.dig_P1 = (uint16_t)(cal[6]  | (cal[7]  << 8));
  bmp_cal.dig_P2 = (int16_t) (cal[8]  | (cal[9]  << 8));
  bmp_cal.dig_P3 = (int16_t) (cal[10] | (cal[11] << 8));
  bmp_cal.dig_P4 = (int16_t) (cal[12] | (cal[13] << 8));
  bmp_cal.dig_P5 = (int16_t) (cal[14] | (cal[15] << 8));
  bmp_cal.dig_P6 = (int16_t) (cal[16] | (cal[17] << 8));
  bmp_cal.dig_P7 = (int16_t) (cal[18] | (cal[19] << 8));
  bmp_cal.dig_P8 = (int16_t) (cal[20] | (cal[21] << 8));
  bmp_cal.dig_P9 = (int16_t) (cal[22] | (cal[23] << 8));

  BMP280_SPI_WriteReg(BMP280_REG_CONFIG, 0x40U);
  BMP280_SPI_WriteReg(BMP280_REG_CTRL_MEAS, 0x27U);
  HAL_Delay(20);
  return 1U;
}

static uint8_t BMP280_ReadMeasurements(float *temp_c, float *press_hpa)
{
  uint8_t raw[6] = {0};
  if (BMP280_SPI_ReadRegs(BMP280_REG_PRESS_MSB, raw, 6) != HAL_OK) { return 0U; }

  int32_t adc_P = (int32_t)(((uint32_t)raw[0] << 12) | ((uint32_t)raw[1] << 4) | ((uint32_t)raw[2] >> 4));
  int32_t adc_T = (int32_t)(((uint32_t)raw[3] << 12) | ((uint32_t)raw[4] << 4) | ((uint32_t)raw[5] >> 4));

  int32_t var1 = ((((adc_T >> 3) - ((int32_t)bmp_cal.dig_T1 << 1))) * ((int32_t)bmp_cal.dig_T2)) >> 11;
  int32_t var2 = (((((adc_T >> 4) - ((int32_t)bmp_cal.dig_T1)) * ((adc_T >> 4) - ((int32_t)bmp_cal.dig_T1))) >> 12)
                  * ((int32_t)bmp_cal.dig_T3)) >> 14;
  bmp_cal.t_fine = var1 + var2;
  int32_t t_x100 = (bmp_cal.t_fine * 5 + 128) >> 8;

  int64_t p_var1 = ((int64_t)bmp_cal.t_fine) - 128000;
  int64_t p_var2 = p_var1 * p_var1 * (int64_t)bmp_cal.dig_P6;
  p_var2 = p_var2 + ((p_var1 * (int64_t)bmp_cal.dig_P5) << 17);
  p_var2 = p_var2 + (((int64_t)bmp_cal.dig_P4) << 35);
  p_var1 = ((p_var1 * p_var1 * (int64_t)bmp_cal.dig_P3) >> 8) + ((p_var1 * (int64_t)bmp_cal.dig_P2) << 12);
  p_var1 = (((((int64_t)1) << 47) + p_var1) * ((int64_t)bmp_cal.dig_P1)) >> 33;

  if (p_var1 == 0) { return 0U; }

  int64_t p = 1048576 - adc_P;
  p = (((p << 31) - p_var2) * 3125) / p_var1;
  p_var1 = (((int64_t)bmp_cal.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
  p_var2 = (((int64_t)bmp_cal.dig_P8) * p) >> 19;
  p = ((p + p_var1 + p_var2) >> 8) + (((int64_t)bmp_cal.dig_P7) << 4);
  uint32_t p_pa = (uint32_t)(p / 256);

  *temp_c = (float)t_x100 / 100.0f;
  *press_hpa = (float)p_pa / 100.0f;
  return 1U;
}

static uint8_t MPU6050_Init(void)
{
  uint8_t who_am_i = 0;

  if (__HAL_I2C_GET_FLAG(&hi2c1, I2C_FLAG_BUSY))
  {
    __HAL_RCC_I2C1_FORCE_RESET();
    HAL_Delay(2);
    __HAL_RCC_I2C1_RELEASE_RESET();
    HAL_I2C_Init(&hi2c1);
  }

  if (HAL_I2C_Mem_Read(&hi2c1, MPU6050_ADDR_LOW, MPU6050_REG_WHO_AM_I,
                       I2C_MEMADD_SIZE_8BIT, &who_am_i, 1, 100) == HAL_OK)
  {
    mpu_dev_addr = MPU6050_ADDR_LOW;
  }
  else if (HAL_I2C_Mem_Read(&hi2c1, MPU6050_ADDR_HIGH, MPU6050_REG_WHO_AM_I,
                            I2C_MEMADD_SIZE_8BIT, &who_am_i, 1, 100) == HAL_OK)
  {
    mpu_dev_addr = MPU6050_ADDR_HIGH;
  }
  else
  {
    return 0U;
  }

  g_obc.mpu_id = who_am_i;
  if (who_am_i == 0x00U || who_am_i == 0xFFU) { return 0U; }

  uint8_t zero = 0x00U;
  HAL_I2C_Mem_Write(&hi2c1, mpu_dev_addr, MPU6050_REG_PWR_MGMT_1, I2C_MEMADD_SIZE_8BIT, &zero, 1, 100);
  HAL_Delay(10);
  HAL_I2C_Mem_Write(&hi2c1, mpu_dev_addr, MPU6050_REG_ACCEL_CFG,  I2C_MEMADD_SIZE_8BIT, &zero, 1, 100);
  HAL_I2C_Mem_Write(&hi2c1, mpu_dev_addr, MPU6050_REG_GYRO_CFG,   I2C_MEMADD_SIZE_8BIT, &zero, 1, 100);
  return 1U;
}

static uint8_t MPU6050_ReadAttitude(float dt_sec)
{
  uint8_t raw[14] = {0};
  if (HAL_I2C_Mem_Read(&hi2c1, mpu_dev_addr, MPU6050_REG_ACCEL_XOUT,
                       I2C_MEMADD_SIZE_8BIT, raw, 14, 100) != HAL_OK)
  {
    return 0U;
  }

  int16_t ax = (int16_t)((raw[0]  << 8) | raw[1]);
  int16_t ay = (int16_t)((raw[2]  << 8) | raw[3]);
  int16_t az = (int16_t)((raw[4]  << 8) | raw[5]);
  int16_t tr = (int16_t)((raw[6]  << 8) | raw[7]);
  int16_t gz = (int16_t)((raw[12] << 8) | raw[13]);

  float ax_g = (float)ax / 16384.0f;
  float ay_g = (float)ay / 16384.0f;
  float az_g = (float)az / 16384.0f;
  float gz_dps = (float)gz / 131.0f;

  g_obc.roll_deg  = atan2f(ay_g, az_g) * RAD_TO_DEG;
  g_obc.pitch_deg = atan2f(-ax_g, sqrtf(ay_g * ay_g + az_g * az_g)) * RAD_TO_DEG;

  /* Kucuk jiroskop gurultu esigini (<0.5 dps) bastirarak Yaw entegrasyonu */
  if (gz_dps > 0.5f || gz_dps < -0.5f)
  {
    float yaw = g_obc.yaw_deg + gz_dps * dt_sec;
    if (yaw > 180.0f)  { yaw -= 360.0f; }
    if (yaw < -180.0f) { yaw += 360.0f; }
    g_obc.yaw_deg = yaw;
  }

  /* MPU-6500 (0x70) icin +21.0 C ofset, MPU-6050 (0x68) icin +36.53 C ofset */
  if (g_obc.mpu_id == 0x70U)
  {
    g_obc.mpu_temp_c = ((float)tr / 333.87f) + 21.0f;
  }
  else
  {
    g_obc.mpu_temp_c = ((float)tr / 340.0f) + 36.53f;
  }

  return 1U;
}
/* USER CODE END 4 */

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}
