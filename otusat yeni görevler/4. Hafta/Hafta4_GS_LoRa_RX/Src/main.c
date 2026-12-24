/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : OTUSAT Hafta 4 - Yer Istasyonu (GS) Alici
  *                   AS32-TTL-100 LoRa (USART2, 9600 bps, IT) ->
  *                   39B Binary Telemetry CRC-16-CCITT Dogrulama ->
  *                   CP2102 USB-TTL (USART1, 115200 bps) Canli PC Ciktisi
  ******************************************************************************
  */
/* USER CODE END Header */
#include "main.h"

/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "telemetry_packet.h"
/* USER CODE END Includes */

/* USER CODE BEGIN PD */
#define LORA_RX_RING_SIZE 256U
/* USER CODE END PD */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
static uint8_t  g_lora_rx_byte = 0;
static volatile uint8_t  g_ring[LORA_RX_RING_SIZE];
static volatile uint16_t g_ring_head = 0;
static volatile uint16_t g_ring_tail = 0;
static volatile uint32_t g_raw_rx_bytes = 0;
static volatile uint32_t g_uart_err_count = 0;

static uint8_t  g_frame_buf[TELEMETRY_PACKET_SIZE] = {0};
static uint16_t g_frame_idx = 0;

volatile uint32_t g_rx_ok_count = 0;
volatile uint32_t g_rx_crc_err_count = 0;
static char g_pc_line[220] = {0};
/* USER CODE END PV */

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */
static int Ring_Pop(uint8_t *out);
static void Format_Float2(float val, char *buf, size_t sz);
static void Format_Float1(float val, char *buf, size_t sz);
static void PC_Print(const char *s);
static void Resync_FrameBuffer(void);
/* USER CODE END PFP */

int main(void)
{
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();

  /* USER CODE BEGIN 2 */
  HAL_Delay(150);

  /* USART2 (LoRa) kesmeli 1-baytlik surekli alimi baslat */
  HAL_UART_Receive_IT(&huart2, &g_lora_rx_byte, 1);

  PC_Print("\r\n====================================================================\r\n");
  PC_Print("OTUSAT Hafta 4 - Yer Istasyonu (GS) Basladi\r\n");
  PC_Print("LoRa RX: USART2 (PA2/PA3, 9600 bps, IT) -> PC: USART1 (115200 bps)\r\n");
  PC_Print("Protokol: OTUSAT 39-Bayt Binary Telemetry (Sync=0xABCD, CRC-16-CCITT)\r\n");
  PC_Print("====================================================================\r\n");

  uint32_t last_rx_tick = HAL_GetTick();
  uint32_t last_hb_tick = HAL_GetTick();
  /* USER CODE END 2 */

  while (1)
  {
    uint8_t b = 0;
    while (Ring_Pop(&b))
    {
      if (g_frame_idx == 0U)
      {
        /* Sync Word Little-Endian 1. bayt: 0xCD */
        if (b == (uint8_t)(TELEMETRY_SYNC_WORD & 0xFFU))
        {
          g_frame_buf[0] = b;
          g_frame_idx = 1U;
        }
      }
      else if (g_frame_idx == 1U)
      {
        /* Sync Word Little-Endian 2. bayt: 0xAB */
        if (b == (uint8_t)((TELEMETRY_SYNC_WORD >> 8) & 0xFFU))
        {
          g_frame_buf[1] = b;
          g_frame_idx = 2U;
        }
        else if (b == (uint8_t)(TELEMETRY_SYNC_WORD & 0xFFU))
        {
          g_frame_buf[0] = b;
          g_frame_idx = 1U;
        }
        else
        {
          g_frame_idx = 0U;
        }
      }
      else
      {
        g_frame_buf[g_frame_idx++] = b;

        if (g_frame_idx == TELEMETRY_PACKET_SIZE)
        {
          TelemetryPacket_t pkt;
          int res = telemetry_deserialize(g_frame_buf, TELEMETRY_PACKET_SIZE, &pkt);
          if (res == 0)
          {
            g_rx_ok_count++;
            last_rx_tick = HAL_GetTick();
            g_frame_idx = 0U;

            /* Gecerli pakette PC13 LED onay flasi */
            HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_RESET);

            char s_temp[16], s_pres[16], s_roll[16], s_pitch[16], s_yaw[16], s_vbat[16], s_ibat[16];
            Format_Float2(pkt.temperature,     s_temp,  sizeof(s_temp));
            Format_Float2(pkt.pressure,        s_pres,  sizeof(s_pres));
            Format_Float1(pkt.attitude_roll,   s_roll,  sizeof(s_roll));
            Format_Float1(pkt.attitude_pitch,  s_pitch, sizeof(s_pitch));
            Format_Float1(pkt.attitude_yaw,    s_yaw,   sizeof(s_yaw));
            Format_Float2(pkt.battery_voltage, s_vbat,  sizeof(s_vbat));
            Format_Float2(pkt.battery_current, s_ibat,  sizeof(s_ibat));

            int n = snprintf(g_pc_line, sizeof(g_pc_line),
                "[RX #%lu | CRC OK 0x%04X | t=%lums | %s | ADCS:%s] "
                "T=%sC P=%shPa | Roll=%s Pitch=%s Yaw=%sdeg | V=%sV I=%sA\r\n",
                (unsigned long)g_rx_ok_count,
                (unsigned int)pkt.checksum,
                (unsigned long)pkt.timestamp_ms,
                telemetry_mode_to_string(pkt.mode),
                (pkt.adcs_status == ADCS_STATUS_ENABLED) ? "ON" : "OFF",
                s_temp, s_pres, s_roll, s_pitch, s_yaw, s_vbat, s_ibat);

            if (n > 0)
            {
              HAL_UART_Transmit(&huart1, (uint8_t *)g_pc_line, (uint16_t)n, 150);
            }

            HAL_Delay(80);
            HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_SET);
          }
          else
          {
            g_rx_crc_err_count++;
            int n = snprintf(g_pc_line, sizeof(g_pc_line),
                "[RX ERR] CRC/Sync hatasi (kod=%d, toplam_err=%lu)\r\n",
                res, (unsigned long)g_rx_crc_err_count);
            if (n > 0)
            {
              HAL_UART_Transmit(&huart1, (uint8_t *)g_pc_line, (uint16_t)n, 100);
            }
            /* Tampon icinde kaymis bir 0xCD 0xAB basligi varsa yakala */
            Resync_FrameBuffer();
          }
        }
      }
    }

    /* PC'den (COM8) tek harfli tanilama komutu: R=C1C1C1, V=C3C3C3, W=433MHz/9600 Yaz, P=Pin+RawDiag */
    uint8_t pc_cmd = 0;
    if (HAL_UART_Receive(&huart1, &pc_cmd, 1, 0) == HAL_OK)
    {
      if (pc_cmd == 'R' || pc_cmd == 'r' || pc_cmd == 'V' || pc_cmd == 'v' || pc_cmd == 'W' || pc_cmd == 'w' || pc_cmd == 'P' || pc_cmd == 'p')
      {
        HAL_UART_AbortReceive_IT(&huart2);
        __HAL_UART_CLEAR_OREFLAG(&huart2);
        __HAL_UART_CLEAR_FEFLAG(&huart2);
        __HAL_UART_CLEAR_NEFLAG(&huart2);
        uint8_t dummy = 0;
        while (HAL_UART_Receive(&huart2, &dummy, 1, 5) == HAL_OK) {}

        int pa3_level = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_3) == GPIO_PIN_SET) ? 1 : 0;
        uint8_t resp[16] = {0};
        uint16_t got = 0;

        if (pc_cmd == 'W' || pc_cmd == 'w')
        {
          uint8_t cfg[6] = {0xC0U, 0x00U, 0x00U, 0x1AU, 0x17U, 0x44U};
          HAL_UART_Transmit(&huart2, cfg, 6, 150);
          HAL_Delay(150);
          uint8_t rcmd[3] = {0xC1U, 0xC1U, 0xC1U};
          HAL_UART_Transmit(&huart2, rcmd, 3, 150);
        }
        else if (pc_cmd == 'V' || pc_cmd == 'v')
        {
          uint8_t vcmd[3] = {0xC3U, 0xC3U, 0xC3U};
          HAL_UART_Transmit(&huart2, vcmd, 3, 150);
        }
        else if (pc_cmd == 'P' || pc_cmd == 'p')
        {
          /* Otomatik Baud + Komut Tarayici (9600, 115200, 57600, 38400, 19200) */
          static const uint32_t bauds[] = {9600U, 115200U, 57600U, 38400U, 19200U};
          static const uint8_t c_c1[3] = {0xC1U, 0xC1U, 0xC1U};
          static const uint8_t c_c3[3] = {0xC3U, 0xC3U, 0xC3U};
          static const uint8_t c_e22[3] = {0xC1U, 0x00U, 0x06U};
          static const uint8_t c_at[4] = {'A', 'T', '\r', '\n'};
          for (uint32_t bi = 0; bi < 5U; bi++)
          {
            HAL_UART_DeInit(&huart2);
            huart2.Init.BaudRate = bauds[bi];
            HAL_UART_Init(&huart2);
            HAL_Delay(15);

            const uint8_t *cmds[4] = {c_c1, c_c3, c_e22, c_at};
            const uint16_t lens[4] = {3U, 3U, 3U, 4U};
            const char *names[4]   = {"C1x3", "C3x3", "C10006", "AT"};

            for (int ci = 0; ci < 4; ci++)
            {
              __HAL_UART_CLEAR_OREFLAG(&huart2);
              __HAL_UART_CLEAR_FEFLAG(&huart2);
              __HAL_UART_CLEAR_NEFLAG(&huart2);
              while (HAL_UART_Receive(&huart2, &dummy, 1, 2) == HAL_OK) {}
              HAL_UART_Transmit(&huart2, (uint8_t *)cmds[ci], lens[ci], 100);
              uint16_t n_got = 0;
              uint32_t st = HAL_GetTick();
              while ((HAL_GetTick() - st) < 180U && n_got < sizeof(resp))
              {
                if (HAL_UART_Receive(&huart2, &resp[n_got], 1, 25) == HAL_OK) { n_got++; }
              }
              if (n_got > 0U)
              {
                int p2 = snprintf(g_pc_line, sizeof(g_pc_line), "[SCAN HIT %lu %s got=%u]", (unsigned long)bauds[bi], names[ci], (unsigned int)n_got);
                for (uint16_t k = 0; k < n_got && p2 < (int)sizeof(g_pc_line) - 6; k++)
                {
                  p2 += snprintf(&g_pc_line[p2], sizeof(g_pc_line) - (size_t)p2, " %02X", resp[k]);
                }
                snprintf(&g_pc_line[p2], sizeof(g_pc_line) - (size_t)p2, "\r\n");
                PC_Print(g_pc_line);
                got = n_got;
              }
            }
          }
          /* 9600 bps'e geri don */
          HAL_UART_DeInit(&huart2);
          huart2.Init.BaudRate = 9600U;
          HAL_UART_Init(&huart2);
        }
        else
        {
          uint8_t rcmd[3] = {0xC1U, 0xC1U, 0xC1U};
          HAL_UART_Transmit(&huart2, rcmd, 3, 150);
        }

        uint32_t t0 = HAL_GetTick();
        while ((HAL_GetTick() - t0) < 500U && got < sizeof(resp))
        {
          if (HAL_UART_Receive(&huart2, &resp[got], 1, 50) == HAL_OK)
          {
            got++;
          }
        }

        int pos = snprintf(g_pc_line, sizeof(g_pc_line), "[DIAG %c | PA3=%d | got=%u]", (char)pc_cmd, pa3_level, (unsigned int)got);
        for (uint16_t i = 0; i < got && pos < (int)sizeof(g_pc_line) - 6; i++)
        {
          pos += snprintf(&g_pc_line[pos], sizeof(g_pc_line) - (size_t)pos, " %02X", resp[i]);
        }
        snprintf(&g_pc_line[pos], sizeof(g_pc_line) - (size_t)pos, "\r\n");
        PC_Print(g_pc_line);
        HAL_UART_Receive_IT(&huart2, &g_lora_rx_byte, 1);
      }
    }

    /* 5 saniye boyunca paket gelmezse durum kalp atisi yazdir */
    uint32_t now = HAL_GetTick();
    if ((now - last_rx_tick) >= 5000U && (now - last_hb_tick) >= 5000U)
    {
      last_hb_tick = now;
      int n = snprintf(g_pc_line, sizeof(g_pc_line),
          "[GS] LoRa dinleniyor... (RX_OK=%lu, CRC_ERR=%lu, RAW_BYTES=%lu, UART_ERR=%lu)\r\n",
          (unsigned long)g_rx_ok_count,
          (unsigned long)g_rx_crc_err_count,
          (unsigned long)g_raw_rx_bytes,
          (unsigned long)g_uart_err_count);
      if (n > 0)
      {
        HAL_UART_Transmit(&huart1, (uint8_t *)g_pc_line, (uint16_t)n, 100);
      }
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

static void MX_USART1_UART_Init(void)
{
  /* PC Canli Telemetri Ciktisi: CP2102 USB-TTL (COM8) */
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
}

static void MX_USART2_UART_Init(void)
{
  /* AS32-TTL-100 LoRa Alici: 9600 bps, 8N1, Kesmeli (IT) */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 9600;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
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

  HAL_GPIO_WritePin(LED_PC13_GPIO_Port, LED_PC13_Pin, GPIO_PIN_SET);

  GPIO_InitStruct.Pin = LED_PC13_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PC13_GPIO_Port, &GPIO_InitStruct);
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2)
  {
    uint16_t next_head = (uint16_t)((g_ring_head + 1U) % LORA_RX_RING_SIZE);
    if (next_head != g_ring_tail)
    {
      g_ring[g_ring_head] = g_lora_rx_byte;
      g_ring_head = next_head;
    }
    g_raw_rx_bytes++;
    HAL_UART_Receive_IT(&huart2, &g_lora_rx_byte, 1);
  }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2)
  {
    g_uart_err_count++;
    __HAL_UART_CLEAR_OREFLAG(huart);
    __HAL_UART_CLEAR_FEFLAG(huart);
    __HAL_UART_CLEAR_NEFLAG(huart);
    __HAL_UART_CLEAR_PEFLAG(huart);
    HAL_UART_Receive_IT(&huart2, &g_lora_rx_byte, 1);
  }
}

static int Ring_Pop(uint8_t *out)
{
  if (g_ring_head == g_ring_tail) { return 0; }
  *out = g_ring[g_ring_tail];
  g_ring_tail = (uint16_t)((g_ring_tail + 1U) % LORA_RX_RING_SIZE);
  return 1;
}

static void Resync_FrameBuffer(void)
{
  /* 1..38 indeksleri arasinda yeni 0xCD 0xAB sync word ara */
  for (uint16_t i = 1U; i < TELEMETRY_PACKET_SIZE; i++)
  {
    if (g_frame_buf[i] == (uint8_t)(TELEMETRY_SYNC_WORD & 0xFFU))
    {
      if ((i + 1U) < TELEMETRY_PACKET_SIZE)
      {
        if (g_frame_buf[i + 1U] == (uint8_t)((TELEMETRY_SYNC_WORD >> 8) & 0xFFU))
        {
          uint16_t rem = (uint16_t)(TELEMETRY_PACKET_SIZE - i);
          memmove(g_frame_buf, &g_frame_buf[i], rem);
          g_frame_idx = rem;
          return;
        }
      }
      else
      {
        g_frame_buf[0] = g_frame_buf[i];
        g_frame_idx = 1U;
        return;
      }
    }
  }
  g_frame_idx = 0U;
}

static void Format_Float2(float val, char *buf, size_t sz)
{
  int32_t scaled = (int32_t)((val >= 0.0f) ? (val * 100.0f + 0.5f) : (val * 100.0f - 0.5f));
  int32_t abs_v = (scaled < 0) ? -scaled : scaled;
  snprintf(buf, sz, "%s%ld.%02ld", (scaled < 0) ? "-" : "", (long)(abs_v / 100), (long)(abs_v % 100));
}

static void Format_Float1(float val, char *buf, size_t sz)
{
  int32_t scaled = (int32_t)((val >= 0.0f) ? (val * 10.0f + 0.5f) : (val * 10.0f - 0.5f));
  int32_t abs_v = (scaled < 0) ? -scaled : scaled;
  snprintf(buf, sz, "%s%ld.%01ld", (scaled < 0) ? "-" : "", (long)(abs_v / 10), (long)(abs_v % 10));
}

static void PC_Print(const char *s)
{
  HAL_UART_Transmit(&huart1, (uint8_t *)s, (uint16_t)strlen(s), 150);
}
/* USER CODE END 4 */

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}
