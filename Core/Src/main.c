/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body - Lab 6 Complete
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "ssd1306.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define DEBOUNCE_DELAY_MS 30U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;
UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART1_UART_Init(void);

/* USER CODE BEGIN PFP */
static void System_UpdateOutputs(uint8_t is_pressed, uint8_t oled_ready);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void System_UpdateOutputs(uint8_t is_pressed, uint8_t oled_ready)
{
    /* 1. Điều khiển LED trên PB0 */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, is_pressed ? GPIO_PIN_SET : GPIO_PIN_RESET);

    /* 2. Cập nhật màn hình OLED nếu đã nhận diện thành công */
    if (oled_ready)
    {
        SSD1306_Fill(0x00);

        SSD1306_SetCursor(0, 0);
        SSD1306_WriteString("STM32 LAB 06");

        SSD1306_SetCursor(0, 20);
        SSD1306_WriteString(is_pressed ? "BUTTON: PRESSED" : "BUTTON: RELEASED");

        SSD1306_SetCursor(0, 36);
        SSD1306_WriteString(is_pressed ? "LED:    ON" : "LED:    OFF");

        SSD1306_UpdateScreen();
    }

    /* 3. Gửi trạng thái về Terminal qua USART1 */
    if (is_pressed)
    {
        const char msg[] = "Button PRESSED | LED ON\r\n";
        HAL_UART_Transmit(&huart1, (uint8_t *)msg, sizeof(msg) - 1, 100);
    }
    else
    {
        const char msg[] = "Button RELEASED | LED OFF\r\n";
        HAL_UART_Transmit(&huart1, (uint8_t *)msg, sizeof(msg) - 1, 100);
    }
}
/* USER CODE END 0 */

int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_USART1_UART_Init();

  /* USER CODE BEGIN 2 */
  uint8_t oled_found = 0;
  /* Scan OLED through I2C1 */
  if (HAL_I2C_IsDeviceReady(&hi2c1, SSD1306_I2C_ADDR, 2, 100) == HAL_OK)
  {
      const char msg1[] = "OLED detected at 0x3C\r\n";
      HAL_UART_Transmit(&huart1, (uint8_t *)msg1, sizeof(msg1) - 1, 100);

      const char msg2[] = "Before SSD1306_Init\r\n";
      HAL_UART_Transmit(&huart1, (uint8_t *)msg2, sizeof(msg2) - 1, 100);

      oled_found = 1;

      SSD1306_Init();

      const char msg3[] = "After SSD1306_Init\r\n";
      HAL_UART_Transmit(&huart1, (uint8_t *)msg3, sizeof(msg3) - 1, 100);
  }
  else
  {
      const char msg[] = "OLED not detected\r\n";
      HAL_UART_Transmit(&huart1, (uint8_t *)msg, sizeof(msg) - 1, 100);
  }

  /* Khởi tạo trạng thái ban đầu: RELEASED / LED OFF */
  uint8_t stable_state = 0;
  uint8_t last_reading = 0;
  uint32_t last_debounce_time = HAL_GetTick();

  System_UpdateOutputs(stable_state, oled_found);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    /* Đọc PB1: mức LOW (GPIO_PIN_RESET) nghĩa là đang nhấn */
    uint8_t current_reading = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_RESET) ? 1 : 0;

    /* Reset bộ đếm thời gian mỗi khi tín hiệu thay đổi (nhấn, thả hoặc dội phím) */
    if (current_reading != last_reading)
    {
        last_debounce_time = HAL_GetTick();
        last_reading = current_reading;
    }

    /* Chỉ xác nhận đổi trạng thái sau khi tín hiệu giữ ổn định đủ 30ms */
    if ((HAL_GetTick() - last_debounce_time) >= DEBOUNCE_DELAY_MS)
    {
        if (current_reading != stable_state)
        {
            stable_state = current_reading;
            System_UpdateOutputs(stable_state, oled_found);
        }
    }
    /* USER CODE END 3 */
    HAL_Delay(1);
  }
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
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

static void MX_USART1_UART_Init(void)
{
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

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);

  /* PB0: LED Output */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* PB1: Push Button Input (Internal Pull-up) */
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}
