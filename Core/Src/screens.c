#include "screens.h"
#include "ssd1306.h"
#include "radio.h"
#include <stdio.h>
#include <string.h>

/* Four individual frames from G031 EXAMPLE_DrawTxt, now on one display.
 * The caller clears/selects the display and flushes it; no delays or I2C
 * address changes here, so all frames work with either OLED address. */
void Screen_DrawExample(uint8_t example)
{
  switch (example) {
    case 0:
      SSD1306_Txt(0,2,"Radio krakow",Font_7x10,Invert);
      SSD1306_Txt(0,25,"*!a@c&",Font_7x10,NoInvert);
      SSD1306_Txt(0,45,"?ay|W",Font_7x10,Invert);
      SSD1306_Txt(70,45,"1+2=3",Font_7x10,NoInvert);
      SSD1306_roundRect(100,0,10,10);
      SSD1306_rect(100,20,10,10);
      break;
    case 1:
      SSD1306_Txt(0,15,"1234+5!",Font_7x10,NoInvert);
      SSD1306_Txt(0,35,"1234+5!",Font_7x10,Invert);
      SSD1306_roundRect(100,0,10,10);
      SSD1306_rect(100,20,10,10);
      break;
    case 2:
      ssd1306_InvertColors();
      SSD1306_Txt(0,15,"Rafa",Font_7x10,Invert);
      SSD1306_Txt(0,35,"Rafa",Font_7x10,NoInvert);
      ssd1306_InvertColors();
      SSD1306_roundRect(100,20,10,10);
      break;
    case 3:
      ssd1306_InvertColors();
      ssd1306_Clr();
      SSD1306_Txt(0,15,"!@#I|$%^&*()_+yX",Font_7x10,NoInvert);
      SSD1306_Txt(0,35,"!@#I|$%^&*()_+yX",Font_7x10,Invert);
      SSD1306_roundRect(100,0,10,10);
      ssd1306_InvertColors(); /* Restore logical color state for other screens. */
      break;
    default: break;
  }
}

void Screen_DrawRadioIntro(void)
{
  SSD1306_Txt(0,0,"Radio",Font_16x26,NoInvert);
  SSD1306_Txt(SSD1306_posX()+5,0,"FM",Font_16x26,NoInvert);
  SSD1306_TxtMiddX(0,32,"Synteza",Font_7x10,NoInvert);
  SSD1306_TxtMiddX(0,45,"czestotliwosci",Font_7x10,NoInvert);
}

void Screen_DrawRadio(void)
{
  char line[24];
  uint16_t frequency = Radio_Frequency();
  uint16_t divider = Radio_Divider();
  SSD1306_Txt(0,0,Radio_Name(),Font_7x10,NoInvert);
  if (Radio_Errors()) {
    snprintf(line,sizeof(line),"PCF ERR:%s%s",
             (Radio_Errors() & 1) ? " 20" : "",
             (Radio_Errors() & 2) ? " 21" : "");
    SSD1306_Txt(0,12,line,Font_7x10,NoInvert);
  } else {
    snprintf(line,sizeof(line),"%04X",(unsigned)RADIO_STEP_DIVIDER);
    SSD1306_Txt(0,12,line,Font_7x10,NoInvert);
    snprintf(line,sizeof(line),"%04X",(unsigned)divider);
    SSD1306_Txt(64,12,line,Font_7x10,NoInvert);
  }
  for (uint8_t i = 0; i < 16; ++i) {
    if (divider & (1U << i)) SSD1306_roundRect(8*i,24,7,7);
    else SSD1306_roundFrame(8*i,24,7,7);
  }
  snprintf(line,sizeof(line),"%3u.%02u",frequency / 100U,frequency % 100U);
  SSD1306_Txt(0,37,line,Font_16x26,NoInvert);
  SSD1306_Txt(106,45,"MHz",Font_7x10,NoInvert);
}

/* USER CODE BEGIN MEASUREMENTS */
void Screen_DrawCalibrationWarning(uint8_t failed)
{
  const uint8_t adc = failed & ANALOG_CAL_ADC1;
  const uint8_t dac = failed & (ANALOG_CAL_DAC_CH1 | ANALOG_CAL_DAC_CH2);
  SSD1306_TxtMiddBK(0, 2, SSD1306_WIDTH, 18, "BRAK", Font_11x18, NoInvert);
  SSD1306_TxtMiddBK(0, 21, SSD1306_WIDTH, 18, "KALIBRACJI", Font_11x18, NoInvert);
  if (adc)
    SSD1306_TxtMiddBK(0, 42, SSD1306_WIDTH, 10, "ADC1 IN1,2,3,6,7,8", Font_7x10, NoInvert);
  if (dac) {
    const char *detail = dac == ANALOG_CAL_DAC_CH1 ? "DAC CH 1" :
                         dac == ANALOG_CAL_DAC_CH2 ? "DAC CH 2" : "DAC CH 1,2";
    SSD1306_TxtMiddBK(0, adc ? 53 : 42, SSD1306_WIDTH, 10, detail, Font_7x10, NoInvert);
  }
}


void Screen_DrawI2CError(uint8_t sources)
{
  const char *cause = "MCP4728A1 + OLED";
  if (sources == SCREEN_I2C_ERROR_MCP)
    cause = "MCP4728A1";
  else if (sources == SCREEN_I2C_ERROR_OLED)
    cause = "OLED";
  SSD1306_TxtMiddX(0, 16, "ERROR I2C", Font_11x18, NoInvert);
  SSD1306_TxtMiddX(0, 40, cause, Font_7x10, NoInvert);
}

#define PCF_DIGIT_WIDTH 8U
#define PCF_DIGIT_HEIGHT 12U

static void DrawPCFNumber(uint8_t x, uint8_t y, const char *text)
{
  // Each byte is one row in the OLED's native pixel grid.
  static const uint8_t glyphs[][PCF_DIGIT_HEIGHT] = {
    /* 0 */ {0x18,0x24,0x42,0x42,0x42,0x42,0x42,0x42,0x42,0x42,0x24,0x18},
    /* 1 */ {0x08,0x18,0x28,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x3E},
    /* 2 */ {0x3C,0x42,0x02,0x02,0x04,0x08,0x10,0x20,0x40,0x40,0x40,0x7E},
    /* 3 */ {0x3C,0x42,0x02,0x02,0x04,0x18,0x04,0x02,0x02,0x02,0x42,0x3C},
    /* 4 */ {0x04,0x0C,0x14,0x14,0x24,0x24,0x44,0x44,0x7E,0x04,0x04,0x04},
    /* 5 */ {0x7E,0x40,0x40,0x40,0x40,0x7C,0x02,0x02,0x02,0x02,0x42,0x3C},
    /* 6 */ {0x1C,0x20,0x40,0x40,0x40,0x7C,0x42,0x42,0x42,0x42,0x42,0x3C},
    /* 7 */ {0x7E,0x02,0x02,0x04,0x04,0x08,0x08,0x10,0x10,0x20,0x20,0x20},
    /* 8 */ {0x3C,0x42,0x42,0x42,0x42,0x3C,0x42,0x42,0x42,0x42,0x42,0x3C},
    /* 9 */ {0x3C,0x42,0x42,0x42,0x42,0x42,0x3E,0x02,0x02,0x02,0x04,0x38},
    /* > */ {0x00,0x00,0x40,0x20,0x10,0x08,0x10,0x20,0x40,0x00,0x00,0x00},
    /* k */ {0x40,0x40,0x40,0x40,0x44,0x48,0x50,0x60,0x50,0x48,0x44,0x42},
    /* . */ {0,0,0,0,0,0,0,0,0,0,0x18,0x18},
    /* - */ {0,0,0,0,0,0x3C,0,0,0,0,0,0},
  };

  static const char glyph_chars[] = "0123456789>k.-";
  for (; *text; ++text, x += PCF_DIGIT_WIDTH) {
    const char *character = strchr(glyph_chars, *text);
    if (!character)
      continue;

    const uint8_t *glyph = glyphs[character - glyph_chars];
    for (uint8_t row = 0; row < PCF_DIGIT_HEIGHT; ++row) {
      for (uint8_t col = 0; col < PCF_DIGIT_WIDTH; ++col) {
        if (glyph[row] & (0x80U >> col))
          ssd1306_DrawPixel(x + col, y + row, White);
      }
    }
  }
}

static void DrawFrequencies(const uint32_t hz[2], uint8_t y, uint8_t large)
{
  char line[12];
  const uint8_t highlight = large && hz[0] != 0U && hz[0] == hz[1];
  for (uint8_t i = 0; i < 2U; ++i) {
    uint8_t x = i * (SSD1306_WIDTH / 2U);
    if (large) {
      if (hz[i] > 999999U)
        snprintf(line, sizeof(line), " >999k");
      else
        snprintf(line, sizeof(line), "%6lu", (unsigned long)hz[i]);
    } else if (hz[i] > 99999U) {
      snprintf(line, sizeof(line), ">99999");
    } else {
      snprintf(line, sizeof(line), " %5lu", (unsigned long)hz[i]);
    }
    // Six 8-pixel glyphs and the original unit fit within each 64-pixel field.
    uint8_t value_width = large ? PCF_DIGIT_WIDTH : Font_7x10.FontWidth;
    uint8_t unit_y = y;
    if (large) {
      uint8_t number_x = x;
      if (highlight) {
        uint8_t leading_width = strspn(line, " ") * PCF_DIGIT_WIDTH;
        uint8_t left = x + leading_width;
        /* The first glyph has at least one blank column. Make room for
           the second margin pixel when all six character cells are used. */
        if (leading_width == 0U)
          ++number_x;
        else
          --left;
        SSD1306_rect(left, y - 1U, x + SSD1306_WIDTH / 2U - left,
                     PCF_DIGIT_HEIGHT + 4U);
        ssd1306_InvertColors();
      }
      DrawPCFNumber(number_x, y + 1U, line);
      unit_y += 5U;
    } else {
      SSD1306_TxtCompact(x, y, line, Font_7x10);
    }
    SSD1306_TxtCompact(x + 6U * value_width + 1U, unit_y, "Hz", Font_7x10);
    if (highlight)
      ssd1306_InvertColors();
  }
}

static uint32_t ScaleADCVoltage(uint16_t code, uint32_t units_per_volt)
{
  // The ADC sees one fifth of the input voltage. VREF+ is nominally 3.2 V.
  return ((uint32_t)code * 16U * units_per_volt + 2047U) / 4095U;
}

uint16_t Screen_DACCentivolts(uint8_t channel, uint16_t code)
{
  uint32_t full_scale = channel < INTERNAL_DAC_COUNT ? 4095U : 4096U;
  return ((uint32_t)code * DAC_MAX_CENTIVOLTS + full_scale / 2U) / full_scale;
}

uint16_t Screen_DACCode(uint8_t channel, uint16_t centivolts)
{
  if (centivolts >= DAC_MAX_CENTIVOLTS)
    return DAC_MAX_VALUE;

  uint32_t full_scale = channel < INTERNAL_DAC_COUNT ? 4095U : 4096U;
  return ((uint32_t)centivolts * full_scale + DAC_MAX_CENTIVOLTS / 2U) /
         DAC_MAX_CENTIVOLTS;
}

void Screen_DrawAnalog(const uint16_t adc[ADC_INPUT_COUNT], uint8_t valid,
                       const uint16_t dac[DAC_VALUE_COUNT], uint8_t selected,
                       const uint32_t hz[2])
{
  char line[18];
  const uint8_t cell_width = 42U;
  const uint8_t margin = 2U;
  const uint8_t column_end = margin + 5U * Font_7x10.FontWidth;
  for (uint8_t i = 0; i < ADC_INPUT_COUNT; ++i) {
    if (valid) {
      uint32_t centivolts = ScaleADCVoltage(adc[i], 100U);
      snprintf(line, sizeof(line), "%u.%02u",
               (unsigned)(centivolts / 100U), (unsigned)(centivolts % 100U));
    } else {
      snprintf(line, sizeof(line), "----");
    }
    uint8_t width = strlen(line) * Font_7x10.FontWidth;
    uint8_t x = (i % 3U) * cell_width + column_end - width;
    SSD1306_TxtCompact(x, (i / 3U) * 12U, line, Font_7x10);
  }

  DrawFrequencies(hz, 26U, 0U);

  for (uint8_t i = 0; i < DAC_VALUE_COUNT; ++i) {
    uint8_t y = 38U + (i / 3U) * 14U;
    uint16_t centivolts = Screen_DACCentivolts(i, dac[i]);
    int digits = snprintf(line, sizeof(line), "%u.%02u",
                          (unsigned)(centivolts / 100U), (unsigned)(centivolts % 100U));
    uint8_t width = digits * Font_7x10.FontWidth;
    uint8_t x = (i % 3U) * cell_width + column_end - width;
    if (i == selected) {
      /* The last two rows of each digit already form the bottom margin. */
      SSD1306_rect(x - margin, y - margin, width + 2U * margin,
                   Font_7x10.FontHeight + margin);
      ssd1306_InvertColors();
    }
    SSD1306_TxtCompact(x, y, line, Font_7x10);
    if (i == selected)
      ssd1306_InvertColors();
  }
}
/* USER CODE END MEASUREMENTS */

/* USER CODE BEGIN FACE */
#include "face_frames.h"

static void FaceDrawPortrait(const uint8_t portrait[FACE_HEIGHT][FACE_ROW_BYTES])
{
  for (uint8_t y = 0; y < FACE_HEIGHT; ++y)
    for (uint8_t x = 0; x < FACE_ROW_BYTES * 8U; ++x)
      if ((portrait[y][x / 8U] & (0x80U >> (x % 8U))) != 0U)
        ssd1306_Pixel(FACE_LEFT + x, y);
}

static void FaceHeart(uint8_t x, uint8_t y)
{
  static const uint16_t rows[] = {
    0x186, 0x3CF, 0x7FF, 0x7FF, 0x3FE, 0x1FC, 0x0F8, 0x070, 0x020
  };
  for (uint8_t row = 0; row < sizeof(rows) / sizeof(rows[0]); ++row)
    for (uint8_t col = 0; col < 11U; ++col)
      if ((rows[row] >> col) & 1U)
        ssd1306_Pixel(x + col, y + row);
}

void Screen_DrawFace(uint8_t frame)
{
  if (frame < 3U) {
    FaceDrawPortrait(face_neutral);
  } else if (frame < 6U) {
    FaceDrawPortrait(face_smile_small);
  } else if (frame < 9U) {
    FaceDrawPortrait(face_smile_medium);
  } else if (frame < 12U) {
    FaceDrawPortrait(face_smile_wide);
  } else if (frame >= 14U && frame < 16U) {
    FaceDrawPortrait(face_wink_left);
  } else if (frame >= 20U && frame < 22U) {
    FaceDrawPortrait(face_wink_right);
  } else if ((frame >= 24U && frame < 27U) || (frame >= 34U && frame < 36U)) {
    FaceDrawPortrait(face_kiss_prepare);
  } else if (frame >= 27U && frame < 34U) {
    FaceDrawPortrait(face_kiss);
    uint8_t step = frame - 27U;
    FaceHeart(87U + step * 4U, 42U - step * 4U);
  } else {
    FaceDrawPortrait(face_smile);
    if (frame >= 36U)
      FaceHeart(111, frame < 40U ? 22U - (frame - 36U) : 18U);
  }
}
/* USER CODE END FACE */

/* USER CODE BEGIN PCF */
void Screen_DrawPCF(const uint16_t values[2], uint8_t selected_byte,
                    uint8_t errors, const uint32_t hz[2],
                    uint16_t adc_in3, uint8_t adc_valid)
{
  const uint8_t byte_spacing = 27U;
  char hex[3];
  char voltage[8] = "----";
  if (adc_valid) {
    uint16_t millivolts = ScaleADCVoltage(adc_in3, 1000U);
    snprintf(voltage, sizeof(voltage), "%u.%03u",
             (unsigned)(millivolts / 1000U), (unsigned)(millivolts % 1000U));
  }
  const uint8_t voltage_width = strlen(voltage) * PCF_DIGIT_WIDTH;
  const uint8_t voltage_x = (SSD1306_WIDTH - voltage_width) / 2U;
  SSD1306_TxtCompact(0, 4, "PLL", Font_7x10);
  DrawPCFNumber(voltage_x, 2, voltage);
  SSD1306_TxtCompact(voltage_x + voltage_width + 2U, 6, "V", Font_7x10);
  if (errors) {
    const char *message = errors == 3U ? "ERR 20/21" :
                          errors == 1U ? "ERR 20" : "ERR 21";
    SSD1306_Txt(0, 14, message, Font_7x10, NoInvert);
  }
  for (uint8_t chip = 0; chip < 2; ++chip) {
    uint8_t x = chip == 0 ? 0 : 79;
    snprintf(hex, sizeof(hex), "%02X", (unsigned)(values[chip] & 0xFFU));
    SSD1306_Txt(x, 23, hex, Font_11x18, NoInvert);
    snprintf(hex, sizeof(hex), "%02X", (unsigned)(values[chip] >> 8));
    SSD1306_Txt(x + byte_spacing, 23, hex, Font_11x18, NoInvert);
    if (chip == selected_byte / 2U)
      SSD1306_rect(x + byte_spacing * (selected_byte % 2U), 41, 22, 1);

    if (hz)
      continue;

    uint8_t y = chip == 0 ? 46 : 57;
    for (uint8_t col = 0; col < 16; ++col) {
      uint8_t bit_x = 8U * col + col / 8U;
      if ((values[chip] & (1U << (15U - (col ^ 8U)))) != 0U)
        SSD1306_roundRect(bit_x, y, 7, 7);
      else
        SSD1306_roundFrame(bit_x, y, 7, 7);
    }
  }
  if (hz)
    DrawFrequencies(hz, 46U, 1U);
}
/* USER CODE END PCF */
