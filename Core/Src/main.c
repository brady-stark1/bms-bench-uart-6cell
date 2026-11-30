#include "main.h"
#include <stdio.h>
#include "bench_config.h"
#include "Peripherals/digital_pins.h"
#include "Voltage/bq79600_bridge.h"
#include "voltage_display.h"

static SPI_HandleTypeDef hspi1;
static UART_HandleTypeDef huart1;
static void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
static void MX_USART1_UART_Init(void);

/* Voltage-only bench loop: no CAN, SOC, balancing, or charge/discharge control. */
int main(void)
{
    bq79600_bringup_result_t bringup = {0};
    bq79600_comm_diag_t diag = {0};
    bq79600_reader_error_t reader_error = BQ79600_READER_ERROR_NONE;
    int32_t cells[BENCH_CELL_COUNT] = {0};
    uint8_t ready = 0U, valid = 0U, have_diag = 0U;
    uint32_t next_report, next_retry, samples = 0U, errors = 0U;
    static const char *const status_names[] = {
        "OK", "INVALID_ARGUMENT", "TIMER_UNAVAILABLE", "RDY_TIMEOUT",
        "SPI_ERROR", "RESPONSE_FORMAT", "RESPONSE_CRC", "ADDRESS_MISMATCH",
        "DEVICE_CONFIG_MISMATCH"
    };
    static const char *const step_names[] = {
        "NONE", "GPIO_WAKE", "STACK_WAKE", "WRITE_DLL_SYNC",
        "ENABLE_AUTO_ADDRESS", "ASSIGN_ADDRESSES", "CONFIGURE_STACK",
        "CONFIGURE_TOP", "READ_DLL_SYNC", "VERIFY_ADDRESSES", "VERIFY_BRIDGE",
        "CONFIGURE_MEASUREMENT", "VERIFY_MEASUREMENT", "DISABLE_COMM_TIMEOUT"
    };
    static const char *const reader_names[] = {
        "NONE", "INVALID_TOPOLOGY", "READY_TIMEOUT", "TRANSFER_TIMEOUT",
        "TRANSFER_FAILED", "BAD_CRC", "BAD_FRAME", "BAD_DEVICE"
    };

    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_SPI1_Init();
    MX_USART1_UART_Init();
    next_report = next_retry = HAL_GetTick();
    for (;;) {
        char report[256];
        size_t length;
        if (ready == 0U && (int32_t)(HAL_GetTick() - next_retry) >= 0) {
            ready = (bq79600_stack_bringup(&hspi1, BENCH_DEVICE_COUNT,
                &bringup) == BQ79600_BRINGUP_OK &&
                bq79600_configure_measurements(&hspi1, BENCH_DEVICE_COUNT,
                    BENCH_CELL_COUNT, &bringup) == BQ79600_BRINGUP_OK);
            have_diag = 0U;
            if (ready == 0U && bringup.failed_step >= BQ79600_STEP_STACK_WAKE) {
                (void)bq79600_read_comm_diagnostics(&hspi1, &diag);
                have_diag = 1U;
            }
            next_retry = HAL_GetTick() + 1000U;
        }
        if (ready != 0U) {
            valid = (bq79600_read_cell_voltages(&hspi1, cells, &reader_error) ==
                BQ79600_BRINGUP_OK);
            if (valid != 0U) {
                samples++;
            } else {
                errors++;
                ready = 0U;
                next_retry = HAL_GetTick() + 1000U;
            }
        } else {
            valid = 0U;
        }
        if ((int32_t)(HAL_GetTick() - next_report) >= 0) {
            int written = snprintf(report, sizeof(report),
                "# bench status=%s step=%s verified=%u/%u bridge=0x%02X "
                "samples=%lu errors=%lu reader=%s\r\n",
                status_names[bringup.status], step_names[bringup.failed_step],
                (unsigned)bringup.verified_stack_devices, (unsigned)BENCH_DEVICE_COUNT,
                (unsigned)bringup.bridge_device_config, (unsigned long)samples,
                (unsigned long)errors, reader_names[reader_error]);
            if (written > 0 && (size_t)written < sizeof(report)) {
                (void)HAL_UART_Transmit(&huart1, (uint8_t *)report,
                    (uint16_t)written, BENCH_UART_TIMEOUT_MS);
            }
            if (have_diag != 0U) {
                written = snprintf(report, sizeof(report),
                    "# bridge read=%s config=0x%02X fault=0x%02X "
                    "comm1=0x%02X comm2=0x%02X probe=%s\r\n",
                    status_names[diag.read_status], (unsigned)diag.device_config,
                    (unsigned)diag.fault_summary, (unsigned)diag.fault_comm1,
                    (unsigned)diag.fault_comm2, status_names[diag.probe_status]);
                if (written > 0 && (size_t)written < sizeof(report)) {
                    (void)HAL_UART_Transmit(&huart1, (uint8_t *)report,
                        (uint16_t)written, BENCH_UART_TIMEOUT_MS);
                }
            }
            length = voltage_display_format(report, sizeof(report), cells, valid);
            (void)HAL_UART_Transmit(&huart1, (uint8_t *)report,
                (uint16_t)length, BENCH_UART_TIMEOUT_MS);
            next_report = HAL_GetTick() + BENCH_DISPLAY_PERIOD_MS;
        }
        HAL_Delay(20U);
    }
}

static void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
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
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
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
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* Keep the existing board's unused control outputs deasserted. */
    HAL_GPIO_WritePin(GPIOB, BENCH_UNUSED_OUTPUT_PINS, GPIO_PIN_RESET);
    gpio.Pin = BENCH_UNUSED_OUTPUT_PINS;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &gpio);

    HAL_GPIO_WritePin(AMS_AFE_CS_GPIO_PORT, AMS_AFE_CS_PIN, GPIO_PIN_SET);
    gpio.Pin = AMS_AFE_CS_PIN;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(AMS_AFE_CS_GPIO_PORT, &gpio);
    gpio.Pin = AMS_AFE_SPI_READY_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(AMS_AFE_SPI_READY_GPIO_PORT, &gpio);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *timer)
{
    if (timer->Instance == TIM6) {
        HAL_IncTick();
    }
}

void Error_Handler(void)
{
    __disable_irq();
    for (;;) {
    }
}
