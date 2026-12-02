/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body - LIS302DL SPI tilt detector
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usb_host.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdint.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define LIS302DL_WHO_AM_I     0x0FU
#define LIS302DL_CTRL_REG1    0x20U
#define LIS302DL_OUT_X        0x29U
#define LIS302DL_OUT_Y        0x2BU
#define LIS302DL_OUT_Z        0x2DU

#define LIS302DL_READ_BIT     0x80U
#define TILT_THRESHOLD        15
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
SPI_HandleTypeDef hspi1;

/* USER CODE BEGIN PV */
volatile uint8_t who_am_i = 0U;
volatile int8_t acc_x = 0;
volatile int8_t acc_y = 0;
volatile int8_t acc_z = 0;
volatile HAL_StatusTypeDef last_spi_status = HAL_OK;

DMA_HandleTypeDef hdma_spi3_tx; // dirty fix
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
void MX_USB_HOST_Process(void);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static inline void LIS302DL_CsLow(void)
{
    HAL_GPIO_WritePin(CS_I2C_SPI_GPIO_Port, CS_I2C_SPI_Pin, GPIO_PIN_RESET);
}

static inline void LIS302DL_CsHigh(void)
{
    HAL_GPIO_WritePin(CS_I2C_SPI_GPIO_Port, CS_I2C_SPI_Pin, GPIO_PIN_SET);
}

static void LIS302DL_WriteReg(uint8_t reg, uint8_t val)
{
    uint8_t tx[2] = { (uint8_t)(reg & 0x7FU), val };

    LIS302DL_CsLow();
    last_spi_status = HAL_SPI_Transmit(&hspi1, tx, 2U, 50U);
    LIS302DL_CsHigh();
}

static uint8_t LIS302DL_ReadReg(uint8_t reg)
{
    uint8_t tx[2] = { (uint8_t)(LIS302DL_READ_BIT | (reg & 0x3FU)), 0x00U };
    uint8_t rx[2] = { 0x00U, 0x00U };

    LIS302DL_CsLow();
    last_spi_status = HAL_SPI_TransmitReceive(&hspi1, tx, rx, 2U, 50U);
    LIS302DL_CsHigh();

    return rx[1];
}

static void LIS302DL_Init(void)
{
    LIS302DL_CsHigh();
    HAL_Delay(10U);

    who_am_i = LIS302DL_ReadReg(LIS302DL_WHO_AM_I);

    /* Active mode (PD=1), 100 Hz ODR, X/Y/Z enabled */
    LIS302DL_WriteReg(LIS302DL_CTRL_REG1, 0x47U);
    HAL_Delay(20U);
}

static void Set_Tilt_Leds(int8_t x, int8_t y)
{
    /* Clear all four LEDs first */
    HAL_GPIO_WritePin(GPIOD, LD4_Pin | LD3_Pin | LD5_Pin | LD6_Pin, GPIO_PIN_RESET);

    int abs_x = abs((int)x);
    int abs_y = abs((int)y);

    if (abs_x < TILT_THRESHOLD && abs_y < TILT_THRESHOLD) {
        return; /* Horizontal / near-flat position */
    }

    if (abs_y >= abs_x) {
        if (y > TILT_THRESHOLD) {
            /* Forward tilt -> Orange LED (LD3) */
            HAL_GPIO_WritePin(GPIOD, LD3_Pin, GPIO_PIN_SET);
        } else if (y < -TILT_THRESHOLD) {
            /* Backward tilt -> Blue LED (LD6) */
            HAL_GPIO_WritePin(GPIOD, LD6_Pin, GPIO_PIN_SET);
        }
    } else {
        if (x < -TILT_THRESHOLD) {
            /* Left tilt -> Green LED (LD4) */
            HAL_GPIO_WritePin(GPIOD, LD4_Pin, GPIO_PIN_SET);
        } else if (x > TILT_THRESHOLD) {
            /* Right tilt -> Red LED (LD5) */
            HAL_GPIO_WritePin(GPIOD, LD5_Pin, GPIO_PIN_SET);
        }
    }
}
/* USER CODE END 0 */

int main(void)
{
  /* MCU Configuration--------------------------------------------------------*/
  HAL_Init();

  /* Configure the system clock */
  SystemClock_Config();

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_USB_HOST_Process();

  /* USER CODE BEGIN 2 */
  LIS302DL_Init();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    acc_x = (int8_t)LIS302DL_ReadReg(LIS302DL_OUT_X);
    acc_y = (int8_t)LIS302DL_ReadReg(LIS302DL_OUT_Y);
    acc_z = (int8_t)LIS302DL_ReadReg(LIS302DL_OUT_Z);

    Set_Tilt_Leds(acc_x, acc_y);
    HAL_Delay(50U);
    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

void SystemClock_Config(void)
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
  hspi1.Init.CLKPolarity = SPI_POLARITY_HIGH;
  hspi1.Init.CLKPhase = SPI_PHASE_2EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /* Configure CS high before enabling output */
  HAL_GPIO_WritePin(CS_I2C_SPI_GPIO_Port, CS_I2C_SPI_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(GPIOD, LD4_Pin|LD3_Pin|LD5_Pin|LD6_Pin, GPIO_PIN_RESET);

  GPIO_InitStruct.Pin = CS_I2C_SPI_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(CS_I2C_SPI_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = LD4_Pin|LD3_Pin|LD5_Pin|LD6_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  (void)file;
  (void)line;
}
#endif /* USE_FULL_ASSERT */
