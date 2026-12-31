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
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define DS3231_ADDRESS 0xD0
#define BMP180_ADDRESS 0xEE
#define BMP180_SEA_LEVEL_PRESSURE 101325.0f
#define BME280_ADDRESS (0x76 << 1)
#define BME280_ID_REGISTER 0xD0
#define BME280_CHIP_ID 0x60
#define BME280_RESET_REGISTER 0xE0
#define BME280_STATUS_REGISTER 0xF3
#define BME280_CALIB_TP_REGISTER 0x88
#define BME280_CALIB_H_REGISTER  0xE1
#define BME280_CTRL_HUM_REGISTER   0xF2
#define BME280_CTRL_MEAS_REGISTER  0xF4
#define BME280_CONFIG_REGISTER     0xF5
// BME280 oversampling options
#define BME280_OSRS_SKIP  0x00
#define BME280_OSRS_1     0x01
#define BME280_OSRS_2     0x02
#define BME280_OSRS_4     0x03
#define BME280_OSRS_8     0x04
#define BME280_OSRS_16    0x05
// BME280 standby time
#define BME280_T_SB_0P5  0x00 // 0,5 ms
// BME280 IIR filter settings
#define BME280_IIR_OFF  0x00
#define BME280_IIR_2    0x01
#define BME280_IIR_4    0x02
#define BME280_IIR_8    0x03
#define BME280_IIR_16   0x04
// BME280 measurement mode
#define BME280_MODE_SLEEP   0x00
#define BME280_MODE_FORCED  0x01
#define BME280_MODE_NORMAL  0x03
// BME280 raw data first register
#define BME280_PRESS_MSB_REGISTER 0xF7

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart4;

/* USER CODE BEGIN PV */
// volatile uint8_t usart2DataReady = 0;
// volatile uint8_t uart4DataReady = 0;
// volatile uint16_t usart2size;
// volatile uint16_t uart4size;

// uint8_t usart2RxData[64];
// uint8_t uart4RxData[64];

// volatile uint16_t ADC_VAL[4];
// volatile int isADCFinished = 0;
// uint32_t countloop = 0;

struct
{
uint8_t seconds;
uint8_t minutes;
uint8_t hours;
uint8_t dayofweek;
uint8_t dayofmonth;
uint8_t month;
uint8_t year;
}
time;

char buffer[17];

uint8_t chip_id = 0; // BME280 chip id received


// BMP180 calibration variables
int16_t AC1, AC2, AC3;
uint16_t AC4, AC5, AC6;
int16_t B1, B2, MB, MC, MD;

int32_t B5; // intermediate value for temperature/ atmospheric pressure calibration

// BME280 Temperature calibration
uint16_t dig_T1;
int16_t  dig_T2, dig_T3;

// BME280 Pressure calibration
uint16_t dig_P1;
int16_t  dig_P2, dig_P3, dig_P4, dig_P5;
int16_t  dig_P6, dig_P7, dig_P8, dig_P9;

// BME280 Humidity calibration
uint8_t  dig_H1;
int16_t  dig_H2;
uint8_t  dig_H3;
int16_t  dig_H4, dig_H5;
int8_t   dig_H6;

// BME280 raw values
int32_t adc_T;
int32_t adc_P;
int32_t adc_H;

int32_t t_fine; // intermediate temperature value
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_UART4_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc);
void pcf8574_write(uint8_t *data, uint16_t size);
void lcd_write_byte(uint8_t value, uint8_t rs);
void lcd_init(void);
void lcd_send_string(const char *str);
void lcd_put_cur(uint8_t row, uint8_t col);
void lcd_send_int(int number);
void lcd_send_float(float number);
uint8_t decToBcd(uint8_t value);
uint8_t bcdToDec(uint8_t value);
void set_time(uint8_t sec, uint8_t min, uint8_t hour, uint8_t dow, uint8_t dom, uint8_t month, uint8_t year);
void get_time(void);
float get_temp(void);
void force_temp_conv(void);
void BMP180_get_calibration(void);
uint16_t BMP180_get_UT(void);
float BMP180_get_temperature(void);
uint32_t BMP180_get_UP(uint8_t oss);
int32_t BMP180_get_pressure(uint8_t oss);
float BMP180_get_altitude(int32_t pressure);
void BME280_reset(void);
void BME280_get_calibration(void);
void BME280_config(uint8_t osrs_h, uint8_t osrs_t, uint8_t osrs_p, uint8_t t_sb, uint8_t filter, uint8_t mode);
void BME280_get_raw(void);
float BME280_get_temperature(void);
float BME280_get_pressure(void);
float BME280_get_humidity(void);
void BME280_measure(float* temperature, float* pressure, float* humidity);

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
  MX_DMA_Init();
  MX_UART4_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
//  HAL_UARTEx_ReceiveToIdle_IT(&huart2, usart2RxData, 64);
//  HAL_UARTEx_ReceiveToIdle_IT(&huart4, uart4RxData, 64);
//  HAL_ADC_Start_DMA(&hadc1, (uint32_t*)ADC_VAL, 4);
  lcd_init();

  if (HAL_I2C_Mem_Read(&hi2c1, BME280_ADDRESS, BME280_ID_REGISTER, 1, &chip_id, 1, 1000) != HAL_OK || chip_id != BME280_CHIP_ID)
  {
	  Error_Handler();
  } //read chip id

  BME280_reset();
  BME280_get_calibration();
  BME280_config(BME280_OSRS_1, BME280_OSRS_2, BME280_OSRS_16, BME280_T_SB_0P5, BME280_IIR_16, BME280_MODE_NORMAL);
  HAL_Delay(120); // delay including max oversampling gap

  float temperature;
  float pressure;
  float humidity;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while(1)
  {
	  BME280_measure(&temperature, &pressure, &humidity);

	  // First screen: temperature and pressure

	  lcd_put_cur(0, 0);
	  snprintf(buffer, sizeof(buffer), "T: %6.2f C     ", temperature);
	  lcd_send_string(buffer);

	  lcd_put_cur(1, 0);
	  snprintf(buffer, sizeof(buffer), "P: %9.2f Pa ", pressure);
	  lcd_send_string(buffer);

	  HAL_Delay(1000);

	  // Second screen: humidity

	  lcd_put_cur(0, 0);
	  snprintf(buffer, sizeof(buffer), "H: %6.2f %%     ", humidity);
	  lcd_send_string(buffer);

	  lcd_put_cur(1, 0);
	  lcd_send_string("                ");

	  HAL_Delay(1000);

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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 180;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Activate the Over-Drive mode
  */
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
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

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV6;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 4;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SEQ_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_2;
  sConfig.Rank = 3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_3;
  sConfig.Rank = 4;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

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
  * @brief UART4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_UART4_Init(void)
{

  /* USER CODE BEGIN UART4_Init 0 */

  /* USER CODE END UART4_Init 0 */

  /* USER CODE BEGIN UART4_Init 1 */

  /* USER CODE END UART4_Init 1 */
  huart4.Instance = UART4;
  huart4.Init.BaudRate = 115200;
  huart4.Init.WordLength = UART_WORDLENGTH_8B;
  huart4.Init.StopBits = UART_STOPBITS_1;
  huart4.Init.Parity = UART_PARITY_NONE;
  huart4.Init.Mode = UART_MODE_TX_RX;
  huart4.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart4.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN UART4_Init 2 */

  /* USER CODE END UART4_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA2_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);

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
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);

  /*Configure GPIO pin : PA5 */
  GPIO_InitStruct.Pin = GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

//void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
//{
//	if (hadc->Instance == ADC1)
//	{
//		isADCFinished = 1;
//	}
//}

void pcf8574_write(uint8_t *data, uint16_t size)
{
	HAL_I2C_Master_Transmit(&hi2c1, 0x4E, data, size, 100);
}

void lcd_write_byte(uint8_t value, uint8_t rs)
{
    uint8_t upper = value & 0xF0;
    uint8_t lower = (value & 0x0F) << 4;

    rs = !!rs;

    uint8_t control = 0x08 | rs;

    uint8_t bytes[4] =
    {
        upper | control | 0x04,
        upper | control,
        lower | control | 0x04,
        lower | control
    };

    pcf8574_write(bytes , 4);
}

void lcd_init(void)
{
    uint8_t init_8bit[2] = {0x3C, 0x38};
    HAL_Delay(50);

    pcf8574_write(init_8bit , 2);
    HAL_Delay(5);

    pcf8574_write(init_8bit , 2);
    HAL_Delay(1);

    pcf8574_write(init_8bit , 2);
    HAL_Delay(10);

    uint8_t init_4bit[2] = {0x2c, 0x28};
    pcf8574_write(init_4bit , 2);
    HAL_Delay(1);

    lcd_write_byte(0x28, 0);
    HAL_Delay(1);

    lcd_write_byte(0x08, 0);
    HAL_Delay(1);

    lcd_write_byte(0x01, 0);
    HAL_Delay(2);

    lcd_write_byte(0x06, 0);
    HAL_Delay(1);

    lcd_write_byte(0x0C, 0);
    HAL_Delay(1);
}

void lcd_send_string(const char *str)
{
    while(*str)
    {
        lcd_write_byte((uint8_t)*str++, 1);
    }
}

void lcd_put_cur(uint8_t row, uint8_t col)
{
    if (row > 1 || col > 15)
    {
        return;
    }

    uint8_t address = (row == 0) ? col : (0x40 + col);
    lcd_write_byte(0x80 | address, 0);
}

void lcd_send_int(int number)
{
    char buffer[12];
    snprintf(buffer, sizeof(buffer), "%d", number);
    lcd_send_string(buffer);
}

void lcd_send_float(float number)
{
    char buffer[20];
    snprintf(buffer, sizeof(buffer), "%.2f", number);
    lcd_send_string(buffer);
}

uint8_t decToBcd(uint8_t value)
{
	return value / 10 << 4 | value % 10;
}

uint8_t bcdToDec(uint8_t value)
{
	return (value >> 4) * 10 + (value & 0x0F);
}

void set_time(uint8_t sec, uint8_t min, uint8_t hour, uint8_t dow, uint8_t dom, uint8_t month, uint8_t year)
{
	uint8_t buffer[7];

	buffer[0] = decToBcd(sec);
	buffer[1] = decToBcd(min);
	buffer[2] = decToBcd(hour);
	buffer[3] = decToBcd(dow);
	buffer[4] = decToBcd(dom);
	buffer[5] = decToBcd(month);
	buffer[6] = decToBcd(year);

	HAL_I2C_Mem_Write(&hi2c1, DS3231_ADDRESS, 0x00, 1, buffer, 7, 1000);
}

void get_time(void)
{
	uint8_t buffer[7];
	HAL_I2C_Mem_Read(&hi2c1, DS3231_ADDRESS, 0x00, 1, buffer, 7, 1000);
	time.seconds = bcdToDec(buffer[0]);
	time.minutes = bcdToDec(buffer[1]);
	time.hours = bcdToDec(buffer[2]);
	time.dayofweek = bcdToDec(buffer[3]);
	time.dayofmonth = bcdToDec(buffer[4]);
	time.month = bcdToDec(buffer[5]);
	time.year = bcdToDec(buffer[6]);
}

float get_temp(void)
{
	uint8_t buffer[2];
	HAL_I2C_Mem_Read(&hi2c1, DS3231_ADDRESS, 0x11, 1, buffer, 2, 1000);
	return (int8_t)buffer[0] + (buffer[1] >> 6) * 0.25f;
}

void force_temp_conv(void)
{
	uint8_t status_register = 0;
	uint8_t control_register = 0;
	HAL_I2C_Mem_Read(&hi2c1, DS3231_ADDRESS, 0x0F, 1, &status_register, 1, 1000);
	if (!(status_register & 0x04))
	{
		HAL_I2C_Mem_Read(&hi2c1, DS3231_ADDRESS, 0x0E, 1, &control_register, 1, 1000);
		control_register |= 0x20;
		HAL_I2C_Mem_Write(&hi2c1, DS3231_ADDRESS, 0x0E, 1, &control_register, 1, 1000);
		uint32_t start = HAL_GetTick();
		while (HAL_GetTick() - start < 300)
		{
			HAL_I2C_Mem_Read(&hi2c1, DS3231_ADDRESS, 0x0E, 1, &control_register, 1, 1000);
			if (!(control_register & 0x20))
			{
				break;
			}
			HAL_Delay(1);
		}

	}
}

void BMP180_get_calibration()
{
	uint8_t buffer[22];
	if (HAL_I2C_Mem_Read(&hi2c1, BMP180_ADDRESS, 0xAA, 1, buffer, 22, 1000) != HAL_OK)
	{
		Error_Handler();
	}

	for (uint8_t i = 0; i < 22; i +=2)
	{
		uint16_t word = (buffer[i] << 8) | buffer[i + 1];

		if (word == 0x0000 || word == 0xFFFF)
		{
			Error_Handler();
		}
	}

	AC1 = (buffer[0] << 8) | buffer[1];
	AC2 = (buffer[2] << 8) | buffer[3];
	AC3 = (buffer[4] << 8) | buffer[5];

	AC4 = (buffer[6] << 8) | buffer[7];
	AC5 = (buffer[8] << 8) | buffer[9];
	AC6 = (buffer[10] << 8) | buffer[11];

	B1 = (buffer[12] << 8) | buffer[13];
	B2 = (buffer[14] << 8) | buffer[15];
	MB = (buffer[16] << 8) | buffer[17];
	MC = (buffer[18] << 8) | buffer[19];
	MD = (buffer[20] << 8) | buffer[21];
}

uint16_t BMP180_get_UT()
{
	uint8_t command = 0x2E;
	uint8_t buffer[2];

	if (HAL_I2C_Mem_Write(&hi2c1, BMP180_ADDRESS, 0xF4, 1, &command, 1, 1000) != HAL_OK)
	{
		Error_Handler();
	}

	HAL_Delay(5);

	if (HAL_I2C_Mem_Read(&hi2c1, BMP180_ADDRESS, 0xF6, 1, buffer, 2, 1000) != HAL_OK)
	{
		Error_Handler();
	}

	return ((uint16_t)buffer[0] << 8) | buffer[1];
}

float BMP180_get_temperature(void)
{
	uint16_t UT = BMP180_get_UT();

	int32_t X1 = (int64_t)(UT - AC6) * AC5 / 32768;
	int32_t X2 = MC * 2048 / (X1 + MD);
	B5 = X1 + X2;
	int32_t T = (B5 + 8) / 16;
	return T / 10.0f;
}

uint32_t BMP180_get_UP(uint8_t oss)
{
	if (oss > 3)
	{
		Error_Handler();
	}

	uint8_t command = 0x34 + (oss << 6);
	uint8_t buffer[3];
	if (HAL_I2C_Mem_Write(&hi2c1, BMP180_ADDRESS, 0xF4, 1, &command, 1, 1000) != HAL_OK)
	{
		Error_Handler();
	}

	switch (oss)
	{
		case 0: HAL_Delay(5); break;
		case 1: HAL_Delay(8); break;
		case 2: HAL_Delay(14); break;
		case 3: HAL_Delay(26); break;
	}

	if (HAL_I2C_Mem_Read(&hi2c1, BMP180_ADDRESS, 0xF6, 1, buffer, 3, 1000) != HAL_OK)
	{
		Error_Handler();
	}

	return (((uint32_t)buffer[0] << 16) | ((uint32_t)buffer[1] << 8) | buffer[2]) >> (8 - oss);
}

int32_t BMP180_get_pressure(uint8_t oss)
{
	uint32_t UP = BMP180_get_UP(oss);
	int32_t B6 = B5 - 4000;
	int32_t X1 = (B2 * ((int64_t)B6 * B6 / 4096)) / 2048;
	int32_t X2 = (int64_t)AC2 * B6 / 2048;
	int32_t X3 = X1 + X2;
	int32_t B3 = (((int64_t)AC1 * 4 + X3) * (1 << oss) + 2) / 4;
	X1 = (int64_t)AC3 * B6 / 8192;
	X2 = B1 * ((int64_t)B6 * B6 / 4096) / 65536;
	X3 = (X1 + X2 + 2) / 4;
	uint32_t B4 = AC4 * (uint64_t)((int64_t)X3 + 32768) / 32768;
	uint32_t B7 = ((int64_t)UP - B3) * (50000 >> oss);

	int32_t p;

	if (B7 < 0x80000000U)
	{
		p = (B7 * 2U) / B4;
	}
	else
	{
		p = (B7 / B4) * 2U;
	}

	X1 = (p / 256) * (p / 256);
	X1 = ((int64_t)X1 * 3038) / 65536;
	X2 = (-7357 * (int64_t)p) / 65536;

	p = p +((int64_t)X1 + X2 + 3791) / 16;

	return p;
}

float BMP180_get_altitude(int32_t pressure)
{
	float ratio = pressure / BMP180_SEA_LEVEL_PRESSURE;
	float altitude = 44330 * (1 - powf(ratio, 0.19029496f));
	return altitude;
}

void BME280_reset(void)
{

	uint8_t reset_command = 0xB6;
	uint8_t status;

	if (HAL_I2C_Mem_Write(&hi2c1, BME280_ADDRESS, BME280_RESET_REGISTER, 1, &reset_command, 1, 1000) != HAL_OK)
	{
	  Error_Handler();
	}

	for (uint8_t attempt = 0; attempt < 5; attempt++)
	{
		HAL_Delay(2);
		if (HAL_I2C_Mem_Read(&hi2c1, BME280_ADDRESS, BME280_STATUS_REGISTER, 1, &status, 1, 1000) != HAL_OK)
		{
		  Error_Handler();
		}
		if ((status & 0x01) == 0)
		{
			break;
		}
	}

	if (status & 0x01)
	{
		Error_Handler();
	}
}

void BME280_get_calibration(void)
{
	uint8_t calib_tp[26];
	uint8_t calib_h[7];

	// get temperature and pressure calibration values
	if (HAL_I2C_Mem_Read(&hi2c1, BME280_ADDRESS, BME280_CALIB_TP_REGISTER, 1, calib_tp, 26, 1000) != HAL_OK)
	{
	  Error_Handler();
	}
	// get humidity_calibration values
	if (HAL_I2C_Mem_Read(&hi2c1, BME280_ADDRESS, BME280_CALIB_H_REGISTER, 1, calib_h, 7, 1000) != HAL_OK)
	{
	  Error_Handler();
	}

	// Temperature coefficients
	dig_T1 = (calib_tp[1] << 8) | calib_tp[0];
	dig_T2 = (calib_tp[3] << 8) | calib_tp[2];
	dig_T3 = (calib_tp[5] << 8) | calib_tp[4];

	// Pressure coefficients
	dig_P1 = (calib_tp[7] << 8) | calib_tp[6];
	dig_P2 = (calib_tp[9] << 8) | calib_tp[8];
	dig_P3 = (calib_tp[11] << 8) | calib_tp[10];
	dig_P4 = (calib_tp[13] << 8) | calib_tp[12];
	dig_P5 = (calib_tp[15] << 8) | calib_tp[14];
	dig_P6 = (calib_tp[17] << 8) | calib_tp[16];
	dig_P7 = (calib_tp[19] << 8) | calib_tp[18];
	dig_P8 = (calib_tp[21] << 8) | calib_tp[20];
	dig_P9 = (calib_tp[23] << 8) | calib_tp[22];

	// Humidity coefficients

	dig_H1 = calib_tp[25];
	dig_H2 = (calib_h[1] << 8) | calib_h[0];
	dig_H3 = calib_h[2];
	dig_H6 = calib_h[6];

	dig_H4 = (calib_h[3] << 4) | (calib_h[4] & 0x0F);
	dig_H5 = (calib_h[5] << 4) | (calib_h[4] >> 4);

	// sign 12 bit humidity coefficients extension

    if (dig_H4 & 0x0800)
    {
        dig_H4 -= 4096;
    }

    if (dig_H5 & 0x0800)
    {
        dig_H5 -= 4096;
    }


}

void BME280_config(uint8_t osrs_h, uint8_t osrs_t, uint8_t osrs_p, uint8_t t_sb, uint8_t filter, uint8_t mode)
{
    if (osrs_t > 5 || osrs_p > 5 || osrs_h > 5 || mode > 3 || t_sb > 7 || filter > 4)
    {
        Error_Handler();
    }

	// humidity register configuration
	if (HAL_I2C_Mem_Write(&hi2c1, BME280_ADDRESS, BME280_CTRL_HUM_REGISTER, 1, &osrs_h, 1, 1000) != HAL_OK)
	{
	  Error_Handler();
	}
	// config register configuration
	uint8_t config = (t_sb << 5)| (filter << 2);
	if (HAL_I2C_Mem_Write(&hi2c1, BME280_ADDRESS, BME280_CONFIG_REGISTER, 1, &config, 1, 1000) != HAL_OK)
	{
	  Error_Handler();
	}
	// ctrl_meas register configuration
	uint8_t ctrl_meas = (osrs_t << 5) | (osrs_p << 2) | mode;
	if (HAL_I2C_Mem_Write(&hi2c1, BME280_ADDRESS, BME280_CTRL_MEAS_REGISTER, 1, &ctrl_meas, 1, 1000) != HAL_OK)
	{
	  Error_Handler();
	}
}

void BME280_get_raw(void)
{
    uint8_t buffer[8];

    if (HAL_I2C_Mem_Read(&hi2c1, BME280_ADDRESS, BME280_PRESS_MSB_REGISTER, 1, buffer, 8, 1000) != HAL_OK)
    {
        Error_Handler();
    }

    adc_P = (buffer[0] << 12) | (buffer[1] << 4) | (buffer[2] >> 4);
    adc_T = (buffer[3] << 12) | (buffer[4] << 4) | (buffer[5] >> 4);
    adc_H = (buffer[6] << 8) | buffer[7];
}

float BME280_get_temperature(void)
{
    int32_t var1 = ((int64_t)((adc_T >> 3) - (dig_T1 << 1)) * dig_T2) >> 11;

    int32_t delta = (adc_T >> 4) - dig_T1;

    int32_t var2 = ((((int64_t)delta * delta) >> 12) * dig_T3) >> 14;

    t_fine = var1 + var2;

    int32_t T = (t_fine * 5 + 128) >> 8;

    return T / 100.0f;
}

float BME280_get_pressure(void)
{
	int64_t var1, var2, p;

	var1 = t_fine - 128000;

    var2 = var1 * var1 * dig_P6;
    var2 += var1 * dig_P5 * (1LL << 17);
    var2 += dig_P4 * (1LL << 35);

    var1 = ((var1 * var1 * dig_P3) >> 8) + var1 * dig_P2 * (1LL << 12);
    var1 = (((1LL << 47) + var1) * dig_P1) >> 33;

    if (var1 == 0)
    {
    	Error_Handler();
    }

    p = 1048576 - adc_P;

    p = (((p << 31) - var2) * 3125) / var1;

    var1 = (dig_P9 * (p >> 13) * (p >> 13)) >> 25;
    var2 = (dig_P8 * p) >> 19;

    p = ((p + var1 + var2) >> 8) + dig_P7 * (1LL << 4);

    return p / 256.0f;
}

float BME280_get_humidity(void)
{
	int64_t h, var1, var2;

	h = t_fine - 76800;

	var1 = ((adc_H << 14) - dig_H4 * (1LL << 20) - dig_H5 * h + 16384) >> 15;
	var2 = ((h * dig_H6) >> 10) * (((h * dig_H3) >> 11) + 32768);
	var2 = (((var2 >> 10) + 2097152) * dig_H2 + 8192) >> 14;

	h = var1 * var2;
	var1 = h >> 15;
	h -= (((var1 * var1) >> 7) * dig_H1) >> 4;

    if (h < 0)
    {
        h = 0;
    }
    else if (h > 419430400)
    {
        h = 419430400;
    }

    return (h >> 12) / 1024.0f;

}

void BME280_measure(float* temperature, float* pressure, float* humidity)
{
	BME280_get_raw();

	*temperature = BME280_get_temperature();
	*pressure = BME280_get_pressure();
	*humidity = BME280_get_humidity();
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
