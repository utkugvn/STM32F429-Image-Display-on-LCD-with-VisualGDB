#include "stm32f4xx_hal.h"
#include "stm32f429i_discovery.h"
#include "stm32f429i_discovery_lcd.h"
#include "stm32f429i_discovery_sdram.h"
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "one.h"
#include "two.h"	
#include "three.h"

#ifndef LCD_FRAME_BUFFER
#define LCD_FRAME_BUFFER ((uint32_t)0xD0000000)   // SDRAM start
#endif

#define LCD_W 240
#define LCD_H 320
#define CX    (LCD_W/2)
#define CY    (LCD_H/2)

static uint16_t(*fb)[LCD_W] = (uint16_t(*)[LCD_W])LCD_FRAME_BUFFER;

static void SystemClock_Config(void);
static void Error_Handler(void);
static void LCD_BlitRGB565(const uint16_t *img, uint16_t srcW, uint16_t srcH);
void DisplayImage(const uint16_t *img);

static inline int clampi(int v, int lo, int hi){ return v<lo ? lo : v>hi ? hi : v; }
static inline int iroundf(float x){ return (int)(x + (x >= 0 ? 0.5f : -0.5f)); }



void DisplayImage(const uint16_t *img)
{
	for (int y = 0; y < LCD_H; ++y)
	{
		for (int x = 0; x < LCD_W; ++x)
		{
			fb[y][x] = img[y * LCD_W + x]; // Convert 2D to 1D index
		}
	}
}


int main(void)
{
	HAL_Init();
	SystemClock_Config();
 
	if (BSP_SDRAM_Init() != SDRAM_OK) {
		Error_Handler();
	}

	memset((void*)LCD_FRAME_BUFFER, 0x00, LCD_W * LCD_H * 2); // Clear it first
	
	BSP_LCD_Init();
	BSP_LCD_LayerDefaultInit(0, LCD_FRAME_BUFFER);
	BSP_LCD_SelectLayer(0);
	BSP_LCD_SetLayerVisible(0, ENABLE);
	BSP_LCD_Clear(LCD_COLOR_BLACK);
	BSP_LCD_DisplayOn();	
	BSP_LCD_SetBackColor(LCD_COLOR_BLACK); // Background
	BSP_LCD_SetTextColor(LCD_COLOR_WHITE); // Foreground/text	

	
	while (1)
	{
		DisplayImage(one);
		HAL_Delay(250);

		DisplayImage(two);
		HAL_Delay(250);
		
		DisplayImage(three);
		HAL_Delay(250);
	}
}


static void SystemClock_Config(void)
{
	RCC_OscInitTypeDef RCC_OscInitStruct = { 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct = { 0 };
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = { 0 };

	__HAL_RCC_PWR_CLK_ENABLE();
	__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

	// Main PLL from HSE=8MHz
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
	RCC_OscInitStruct.HSEState       = RCC_HSE_ON;
	RCC_OscInitStruct.PLL.PLLState   = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
	RCC_OscInitStruct.PLL.PLLM       = 8; // 8/8 = 1 MHz
	RCC_OscInitStruct.PLL.PLLN       = 336; // 1 * 336 = 336 MHz
	RCC_OscInitStruct.PLL.PLLP       = RCC_PLLP_DIV2; // 168 MHz SYSCLK
	RCC_OscInitStruct.PLL.PLLQ       = 7; // ~48 MHz
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
		Error_Handler();
	}

	// (Optional on some parts; safe to call) enable OverDrive for 168 MHz
	if (HAL_PWREx_EnableOverDrive() != HAL_OK) {
		Error_Handler();
	}

	// Buses
	RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK  |
	                                   RCC_CLOCKTYPE_SYSCLK |
	                                   RCC_CLOCKTYPE_PCLK1 |
	                                   RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1; // 168 MHz
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4; // 42 MHz
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2; // 84 MHz
	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK) {
		Error_Handler();
	}

	// LTDC pixel clock from PLLSAI
	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_LTDC;
	PeriphClkInitStruct.PLLSAI.PLLSAIN       = 192;
	PeriphClkInitStruct.PLLSAI.PLLSAIR       = 4;
	PeriphClkInitStruct.PLLSAIDivR           = RCC_PLLSAIDIVR_4; // ~12 MHz
	if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK) {
		Error_Handler();
	}
}

static void Error_Handler(void)
{
	// Blink PG14 fast to indicate a fatal error
	__HAL_RCC_GPIOG_CLK_ENABLE();
	GPIO_InitTypeDef g = { 0 };
	g.Pin = GPIO_PIN_14;
	g.Mode = GPIO_MODE_OUTPUT_PP;
	g.Pull = GPIO_NOPULL;
	g.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOG, &g);
}
