/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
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
  uint32_t sample_count;
  uint8_t  bmp_id;          /* SPI1: BMP280=0x58, BME280=0x60 */
  uint8_t  bmp_ok;
  uint8_t  mpu_id;          /* I2C1: MPU-6050 WHO_AM_I=0x68 */
  uint8_t  mpu_ok;
  int32_t  bmp_temp_c_x100; /* 0.01 C (orn: 2435 -> 24.35 C) */
  uint32_t bmp_press_pa;    /* Pascal (orn: 91245 -> 912.45 hPa) */
  int32_t  mpu_ax_mg;       /* milli-g */
  int32_t  mpu_ay_mg;
  int32_t  mpu_az_mg;
  int32_t  mpu_gx_dps10;    /* 0.1 deg/s */
  int32_t  mpu_gy_dps10;
  int32_t  mpu_gz_dps10;
  int32_t  mpu_temp_c_x100; /* 0.01 C */
  uint32_t uart_tx_count;
} SensorTelemetry_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* BMP280 (SPI1) Register Adresleri */
#define BMP280_REG_ID          0xD0U
#define BMP280_REG_RESET       0xE0U
#define BMP280_REG_CTRL_MEAS   0xF4U
#define BMP280_REG_CONFIG      0xF5U
#define BMP280_REG_PRESS_MSB   0xF7U
#define BMP280_REG_CALIB00     0x88U

/* MPU-6050 (I2C1) Register Adresleri */
#define MPU6050_ADDR_LOW       (0x68U << 1)
#define MPU6050_ADDR_HIGH      (0x69U << 1)
#define MPU6050_REG_WHO_AM_I   0x75U
#define MPU6050_REG_PWR_MGMT_1 0x6BU
#define MPU6050_REG_GYRO_CFG   0x1BU
#define MPU6050_REG_ACCEL_CFG  0x1CU
#define MPU6050_REG_ACCEL_XOUT 0x3BU
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
BMP280_Calib_t bmp_cal = {0};
volatile SensorTelemetry_t g_sensor = {0};
char g_uart_line[180] = {0};
uint16_t mpu_dev_addr = MPU6050_ADDR_LOW;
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
static uint8_t BMP280_ReadMeasurements(int32_t *temp_x100, uint32_t *press_pa);
static uint8_t MPU6050_Init(void);
static uint8_t MPU6050_ReadMeasurements(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_I2C1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  /* Sensorlerin guclenmesi icin kisa bekleme */
  HAL_Delay(100);

  /* 1) SPI1 uzerinden BMP280 baslatma ve Chip ID (0xD0) okuma */
  g_sensor.bmp_ok = BMP280_Init();

  /* 2) I2C1 uzerinden MPU-6050 baslatma ve WHO_AM_I (0x75) okuma */
  g_sensor.mpu_ok = MPU6050_Init();

  /* Baslangic durum mesajini UART uzerinden gonder */
  int boot_len = snprintf(g_uart_line, sizeof(g_uart_line),
      "OTUSAT Hafta3 Basladi | BMP280(SPI) ID=0x%02X (%s) | MPU6050(I2C) ID=0x%02X (%s)\r\n",
      g_sensor.bmp_id, g_sensor.bmp_ok ? "OK" : "ERR",
      g_sensor.mpu_id, g_sensor.mpu_ok ? "OK" : "ERR");
  if (boot_len > 0)
  {
    HAL_UART_Transmit(&huart1, (uint8_t *)g_uart_line, (uint16_t)boot_len, 100);
  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    int32_t t_x100 = 0;
    uint32_t p_pa = 0;

    /* SPI1: BMP280 sicaklik ve basinc okuma */
    if (g_sensor.bmp_ok)
    {
      if (BMP280_ReadMeasurements(&t_x100, &p_pa))
      {
        g_sensor.bmp_temp_c_x100 = t_x100;
        g_sensor.bmp_press_pa = p_pa;
      }
    }

    /* I2C1: MPU-6050 ivme, jiroskop ve sicaklik okuma */
    if (g_sensor.mpu_ok)
    {
      MPU6050_ReadMeasurements();
    }

    g_sensor.sample_count++;

    /* Okunan verileri okunakli formatta USART1 (115200 bps, 8N1) uzerinden aktar */
    int32_t bt = g_sensor.bmp_temp_c_x100;
    int32_t bt_abs = (bt < 0) ? -bt : bt;
    uint32_t bp_hpa_int = g_sensor.bmp_press_pa / 100U;
    uint32_t bp_hpa_dec = g_sensor.bmp_press_pa % 100U;
    int32_t mt = g_sensor.mpu_temp_c_x100;
    int32_t mt_abs = (mt < 0) ? -mt : mt;

    int len = snprintf(g_uart_line, sizeof(g_uart_line),
        "[#%lu] BMP280(SPI,0x%02X) T=%s%ld.%02ldC P=%lu.%02luhPa | MPU6050(I2C,0x%02X) Ax=%ld Ay=%ld Az=%ldmg Gx=%ld Gy=%ld Gz=%ld T=%s%ld.%02ldC\r\n",
        (unsigned long)g_sensor.sample_count,
        g_sensor.bmp_id,
        (bt < 0) ? "-" : "", (long)(bt_abs / 100), (long)(bt_abs % 100),
        (unsigned long)bp_hpa_int, (unsigned long)bp_hpa_dec,
        g_sensor.mpu_id,
        (long)g_sensor.mpu_ax_mg, (long)g_sensor.mpu_ay_mg, (long)g_sensor.mpu_az_mg,
        (long)g_sensor.mpu_gx_dps10, (long)g_sensor.mpu_gy_dps10, (long)g_sensor.mpu_gz_dps10,
        (mt < 0) ? "-" : "", (long)(mt_abs / 100), (long)(mt_abs % 100));

    if (len > 0)
    {
      if (HAL_UART_Transmit(&huart1, (uint8_t *)g_uart_line, (uint16_t)len, 100) == HAL_OK)
      {
        g_sensor.uart_tx_count++;
      }
    }

    /* Gorsel durum gostergesi (PC13): iki sensor de aktifse hizli (300ms), tek sensorse yavas (1000ms) */
    if (g_sensor.bmp_ok && g_sensor.mpu_ok)
    {
      HAL_GPIO_TogglePin(LED_PC13_GPIO_Port, LED_PC13_Pin);
      HAL_Delay(300);
    }
    else if (g_sensor.bmp_ok || g_sensor.mpu_ok)
    {
      HAL_GPIO_TogglePin(LED_PC13_GPIO_Port, LED_PC13_Pin);
      HAL_Delay(1000);
    }
    else
    {
      /* Hic sensor okunamadiysa 2 saniyede bir kisa uyari flasi */
      HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_RESET);
      HAL_Delay(60);
      HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_SET);
      HAL_Delay(1940);
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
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

  /** Initializes the CPU, AHB and APB buses clocks
  */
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

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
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
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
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
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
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
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin : LED_PC13_Pin */
  GPIO_InitStruct.Pin = LED_PC13_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PC13_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : BMP_CS_Pin */
  GPIO_InitStruct.Pin = BMP_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(BMP_CS_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
static HAL_StatusTypeDef BMP280_SPI_ReadRegs(uint8_t reg, uint8_t *buf, uint16_t len)
{
  uint8_t tx[32] = {0};
  uint8_t rx[32] = {0};
  HAL_StatusTypeDef st;

  if (len + 1U > sizeof(tx))
  {
    return HAL_ERROR;
  }

  tx[0] = (uint8_t)(reg | 0x80U); /* SPI okuma: MSB = 1 */
  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_RESET);
  st = HAL_SPI_TransmitReceive(&hspi1, tx, rx, (uint16_t)(len + 1U), 100);
  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_SET);

  if (st == HAL_OK)
  {
    memcpy(buf, &rx[1], len);
  }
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

static uint8_t BMP280_Init(void)
{
  uint8_t id = 0;
  uint8_t cal[24] = {0};

  /* CSB dusen kenari ile BMP280'i SPI moduna gecir */
  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_RESET);
  HAL_Delay(2);
  HAL_GPIO_WritePin(BMP_CS_GPIO_Port, BMP_CS_Pin, GPIO_PIN_SET);
  HAL_Delay(5);

  if (BMP280_SPI_ReadRegs(BMP280_REG_ID, &id, 1) != HAL_OK)
  {
    return 0U;
  }
  g_sensor.bmp_id = id;
  if (id != 0x58U && id != 0x60U)
  {
    /* Kisa reset sonrasi bir kez daha dene */
    BMP280_SPI_WriteReg(BMP280_REG_RESET, 0xB6U);
    HAL_Delay(10);
    if (BMP280_SPI_ReadRegs(BMP280_REG_ID, &id, 1) != HAL_OK)
    {
      return 0U;
    }
    g_sensor.bmp_id = id;
    if (id != 0x58U && id != 0x60U)
    {
      return 0U;
    }
  }

  /* 24 baytlik fabrika kalibrasyon register'larini (0x88..0x9F) oku */
  if (BMP280_SPI_ReadRegs(BMP280_REG_CALIB00, cal, 24) != HAL_OK)
  {
    return 0U;
  }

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

  /* Standby 125 ms, IIR filter kapali, 4-wire SPI */
  BMP280_SPI_WriteReg(BMP280_REG_CONFIG, 0x40U);
  /* Temp x1, Press x1, Normal mode */
  BMP280_SPI_WriteReg(BMP280_REG_CTRL_MEAS, 0x27U);
  HAL_Delay(20);
  return 1U;
}

static uint8_t BMP280_ReadMeasurements(int32_t *temp_x100, uint32_t *press_pa)
{
  uint8_t raw[6] = {0};
  if (BMP280_SPI_ReadRegs(BMP280_REG_PRESS_MSB, raw, 6) != HAL_OK)
  {
    return 0U;
  }

  int32_t adc_P = (int32_t)(((uint32_t)raw[0] << 12) | ((uint32_t)raw[1] << 4) | ((uint32_t)raw[2] >> 4));
  int32_t adc_T = (int32_t)(((uint32_t)raw[3] << 12) | ((uint32_t)raw[4] << 4) | ((uint32_t)raw[5] >> 4));

  /* Bosch BMP280 Datasheet Sicaklik Kompanzasyonu (0.01 C) */
  int32_t var1 = ((((adc_T >> 3) - ((int32_t)bmp_cal.dig_T1 << 1))) * ((int32_t)bmp_cal.dig_T2)) >> 11;
  int32_t var2 = (((((adc_T >> 4) - ((int32_t)bmp_cal.dig_T1)) * ((adc_T >> 4) - ((int32_t)bmp_cal.dig_T1))) >> 12)
                  * ((int32_t)bmp_cal.dig_T3)) >> 14;
  bmp_cal.t_fine = var1 + var2;
  *temp_x100 = (bmp_cal.t_fine * 5 + 128) >> 8;

  /* Bosch BMP280 Datasheet 64-bit Basinc Kompanzasyonu (Pa) */
  int64_t p_var1 = ((int64_t)bmp_cal.t_fine) - 128000;
  int64_t p_var2 = p_var1 * p_var1 * (int64_t)bmp_cal.dig_P6;
  p_var2 = p_var2 + ((p_var1 * (int64_t)bmp_cal.dig_P5) << 17);
  p_var2 = p_var2 + (((int64_t)bmp_cal.dig_P4) << 35);
  p_var1 = ((p_var1 * p_var1 * (int64_t)bmp_cal.dig_P3) >> 8) + ((p_var1 * (int64_t)bmp_cal.dig_P2) << 12);
  p_var1 = (((((int64_t)1) << 47) + p_var1) * ((int64_t)bmp_cal.dig_P1)) >> 33;

  if (p_var1 == 0)
  {
    *press_pa = 0U;
    return 0U;
  }

  int64_t p = 1048576 - adc_P;
  p = (((p << 31) - p_var2) * 3125) / p_var1;
  p_var1 = (((int64_t)bmp_cal.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
  p_var2 = (((int64_t)bmp_cal.dig_P8) * p) >> 19;
  p = ((p + p_var1 + p_var2) >> 8) + (((int64_t)bmp_cal.dig_P7) << 4);
  *press_pa = (uint32_t)(p / 256);
  return 1U;
}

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

  g_sensor.mpu_id = who_am_i;
  if (who_am_i == 0x00U || who_am_i == 0xFFU)
  {
    return 0U;
  }

  /* Uyku modundan cikar (PWR_MGMT_1 = 0x00), +/-2g ve +/-250 dps ayarla */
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
  {
    return 0U;
  }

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
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
