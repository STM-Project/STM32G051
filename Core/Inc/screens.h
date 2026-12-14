#ifndef SCREENS_H
#define SCREENS_H
#include "main.h"
#include "analog.h"
#include "mcp4728.h"
/* USER CODE BEGIN MEASUREMENTS */
#define DAC_VALUE_COUNT (INTERNAL_DAC_COUNT + MCP4728_CHANNEL_COUNT)
#define DAC_MAX_VALUE 4095U
/* 3.2 V reference with the OPA197 gain of 1 + 3.3/1 = 4.3. */
#define DAC_MAX_CENTIVOLTS 1376U
uint16_t Screen_DACCentivolts(uint8_t channel, uint16_t code);
uint16_t Screen_DACCode(uint8_t channel, uint16_t centivolts);
enum {
  SCREEN_I2C_ERROR_MCP = 1U << 0,
  SCREEN_I2C_ERROR_OLED = 1U << 1
};
void Screen_DrawI2CError(uint8_t sources);
void Screen_DrawCalibrationWarning(uint8_t failed);
/* Pass DAC_VALUE_COUNT to draw without a selected DAC. */
void Screen_DrawAnalog(const uint16_t adc[ADC_INPUT_COUNT], uint8_t valid,
                       const uint16_t dac[DAC_VALUE_COUNT], uint8_t selected,
                       const uint32_t hz[2]);
/* USER CODE END MEASUREMENTS */
/* USER CODE BEGIN FACE */
void Screen_DrawFace(uint8_t frame);
/* USER CODE END FACE */
/* USER CODE BEGIN PCF */
void Screen_DrawPCF(const uint16_t values[2], uint8_t selected_byte,
                    uint8_t errors, const uint32_t hz[2],
                    uint16_t adc_in3, uint8_t adc_valid);
/* USER CODE END PCF */
void Screen_DrawExample(uint8_t example);
void Screen_DrawRadio(void);
void Screen_DrawRadioIntro(void);
#endif
