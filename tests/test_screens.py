#!/usr/bin/env python3
"""Render actual fonts/screens/SSD1306 code into a simulated OLED framebuffer."""
import pathlib
import re
import shutil
import subprocess
import tempfile
root = pathlib.Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
    out = pathlib.Path(tmp)
    for name in ('screens', 'ssd1306', 'fonts'):
        for folder, ext in [('Src', 'c'), ('Inc', 'h')]:
            shutil.copy(root/'Core'/folder/(name+'.'+ext), out/(name+'.'+ext))
    # Instrument only the temporary driver copy to catch any clipped output.
    driver = out/'ssd1306.c'
    instrumented = driver.read_text().replace(
        'char ssd1306_WriteChar(char ch,', 'static char DrawCharImpl(char ch,').replace(
        'void ssd1306_DrawPixel(uint8_t x,', 'static void DrawPixelImpl(uint8_t x,')
    instrumented += """
#include <assert.h>
extern unsigned check_bounds;
char ssd1306_WriteChar(char ch, FontDef font, SSD1306_COLOR color) {
  char result = DrawCharImpl(ch, font, color);
  if (check_bounds) assert(result == ch);
  return result;
}
void ssd1306_DrawPixel(uint8_t x, uint8_t y, SSD1306_COLOR color) {
  if (check_bounds) assert(x < SSD1306_WIDTH && y < SSD1306_HEIGHT);
  DrawPixelImpl(x, y, color);
}
"""
    driver.write_text(instrumented)
    shutil.copy(root/'Core/Inc/radio.h',out/'radio.h')
    shutil.copy(root/'Core/Inc/analog.h',out/'analog.h')
    shutil.copy(root/'Core/Inc/mcp4728.h',out/'mcp4728.h')
    shutil.copy(root/'Core/Inc/face_frames.h',out/'face_frames.h')
    (out/'main.h').write_text('''#ifndef MOCK_MAIN_H
#define MOCK_MAIN_H
#include <stdint.h>
typedef enum { HAL_OK, HAL_ERROR } HAL_StatusTypeDef;
#define MIDDLE(start,bg,width) ((start)+((bg)-(width))/2)
void HAL_Delay(uint32_t);
#endif
''')
    (out/'i2c.h').write_text('''#include "main.h"
uint8_t SSD1306_WriteCommand(uint16_t, uint8_t);
uint8_t SSD1306_WriteData(uint16_t, uint8_t *, uint16_t);
''')
    stations = re.findall(r'\{"([^"\n]+)", (\d+)\}', (root/'Core/Src/radio.c').read_text())
    assert len(stations) == 24
    presets = ','.join('{"'+name+'",'+freq+'}' for name, freq in stations)
    harness = '''
#include "screens.h"
#include "ssd1306.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static uint8_t frame[1024], frames[4][1024], page, error;
static uint16_t address=0x78;
static unsigned delays, writes;
static uint8_t fail_oled_command, fail_oled_data;
unsigned check_bounds=1;
static const char *station_name="Radio Krakow";
static uint16_t station_frequency=10160, station_divider=3179;
void HAL_Delay(uint32_t ms) { (void)ms; ++delays; }
const char *Radio_Name(void) { return station_name; }
uint16_t Radio_Frequency(void) { return station_frequency; }
uint16_t Radio_Divider(void) { return station_divider; }
uint8_t Radio_Errors(void) { return error; }
uint8_t SSD1306_WriteCommand(uint16_t addr, uint8_t command) {
  assert(addr==address);
  if (fail_oled_command) return 1;
  if (command>=0xB0 && command<=0xB7) page=command-0xB0;
  return 0;
}
uint8_t SSD1306_WriteData(uint16_t addr, uint8_t *data, uint16_t size) {
  assert(addr==address && size==128 && page<8);
  if (fail_oled_data) return 3;
  memcpy(frame+page*128,data,size); ++writes;
  return 0;
}
static void draw(unsigned n) {
  writes=0;
  SSD1306_DispBK(address,NoInvert);
  Screen_DrawExample(n);
  ssd1306_UpdateScreen();
  assert(writes==8);
}
static unsigned pixels(unsigned x0, unsigned y0, unsigned w, unsigned h) {
  unsigned count=0;
  for(unsigned y=y0;y<y0+h;y++) for(unsigned x=x0;x<x0+w;x++)
    count += (frame[(y/8)*128+x] >> (y%8)) & 1;
  return count;
}
static void assert_text(unsigned x0, unsigned y0, const char *text, unsigned width, unsigned inverted) {
  for (; *text; ++text, x0 += width) {
    const uint16_t *glyph = Font_7x10.data + (*text - ' ') * Font_7x10.FontHeight;
    for (unsigned y=0; y<Font_7x10.FontHeight; ++y)
      for (unsigned x=0; x<width; ++x)
        assert(pixels(x0+x,y0+y,1,1) == (((glyph[y] >> (15-x)) & 1U) ^ inverted));
  }
}
int main(void) {
  for (uint8_t channel=0; channel<DAC_VALUE_COUNT; ++channel) {
    for (uint16_t cv=0; cv<=DAC_MAX_CENTIVOLTS; ++cv) {
      uint16_t code = Screen_DACCode(channel,cv);
      assert(code<=DAC_MAX_VALUE && Screen_DACCentivolts(channel,code)==cv);
    }
    assert(Screen_DACCode(channel,0)==0);
    assert(Screen_DACCode(channel,DAC_MAX_CENTIVOLTS)==DAC_MAX_VALUE);
  }
  uint16_t adc[ADC_INPUT_COUNT]={0,222,2048,666,777,4095};
  const char *voltages[ADC_INPUT_COUNT]={"0.00","0.87","8.00","2.60","3.04","16.00"};
  uint16_t dac[DAC_VALUE_COUNT]={0,4095,1234,789,2345,4095};
  const char *dac_voltages[DAC_VALUE_COUNT]={"0.00","13.76","4.15","2.65","7.88","13.76"};
  const uint32_t hz[][2]={{1234,25000},{0,99999},{100000,UINT32_MAX}};
  const char *labels[][2]={{"  1234"," 25000"},{"     0"," 99999"},
                           {">99999",">99999"}};
  for (unsigned selected=0; selected<=DAC_VALUE_COUNT; ++selected) {
    SSD1306_DispBK(address,NoInvert);
    Screen_DrawAnalog(adc,1,dac,selected,hz[selected%3]);
    ssd1306_UpdateScreen();
    for (unsigned i=0; i<ADC_INPUT_COUNT; ++i) {
      unsigned x=(i%3)*42+37-7*strlen(voltages[i]);
      assert_text(x,(i/3)*12,voltages[i],7,0);
    }
    assert_text(0,26,labels[selected%3][0],7,0);
    assert_text(64,26,labels[selected%3][1],7,0);
    assert(pixels(42,26,1,10)==0 && pixels(106,26,1,10)==0);
    assert_text(43,26,"Hz",7,0);
    assert_text(107,26,"Hz",7,0);
    assert(pixels(57,26,7,10)==0 && pixels(121,26,7,10)==0);
    for (unsigned i=0; i<DAC_VALUE_COUNT; ++i) {
      unsigned cell=(i%3)*42, y=38+(i/3)*14;
      unsigned width=7*strlen(dac_voltages[i]);
      unsigned x=cell+37-width;
      unsigned margin=i==selected ? 2 : 0;
      assert_text(x,y,dac_voltages[i],7,i==selected);
      assert(pixels(x-2,y-2,width+4,2)==margin*(width+4));
      assert(pixels(x-2,y+8,width+4,2)==margin*(width+4));
      assert(pixels(x-2,y+10,width+4,2)==0);
      assert(pixels(x-2,y,2,10)==margin*10);
      assert(pixels(x+width,y,2,10)==margin*10);
      assert(pixels(cell,y-2,x-2-cell,14)==0);
      assert(pixels(cell+39,y-2,3,14)==0);
    }
  }
  const char *causes[] = {"MCP4728A1", "OLED", "MCP4728A1 + OLED"};
  for (uint8_t sources=1; sources<=3; ++sources) {
    const char *cause = causes[sources-1];
    SSD1306_DispBK(address,NoInvert);
    Screen_DrawI2CError(sources);
    assert(ssd1306_UpdateScreen()==0);
    assert(pixels(14,16,99,18)>0);
    assert_text((128-strlen(cause)*7)/2,40,cause,7,0);
    assert(pixels(0,0,128,14)==0 && pixels(0,52,128,12)==0);
  }
  writes=0;
  fail_oled_command=1;
  assert(ssd1306_UpdatePage(0)!=0 && writes==0);
  assert(ssd1306_Init()!=0 && writes==0);
  fail_oled_command=0;
  fail_oled_data=1;
  assert(ssd1306_UpdatePage(0)!=0 && writes==0);
  assert(ssd1306_UpdateScreen()!=0 && writes==0);
  assert(ssd1306_Init()!=0 && writes==0);
  fail_oled_data=0;
  assert(ssd1306_Init()==0 && writes==8);

  /* A glyph ending exactly at the right/bottom edges is valid. */
  SSD1306_DispBK(address,NoInvert);
  ssd1306_SetCursor(121,54);
  assert(ssd1306_WriteChar('8',Font_7x10,White)=='8');
  ssd1306_UpdateScreen(); assert(pixels(121,54,7,10)>0);
  check_bounds=0; /* Deliberately out-of-bounds glyph tests. */
  ssd1306_SetCursor(122,54); assert(ssd1306_WriteChar('8',Font_7x10,White)==0);
  ssd1306_SetCursor(121,55); assert(ssd1306_WriteChar('8',Font_7x10,White)==0);
  check_bounds=1;

  for(unsigned i=0;i<4;i++) {
    draw(i); memcpy(frames[i],frame,sizeof(frame));
    draw(i); assert(memcmp(frames[i],frame,sizeof(frame))==0);
    for(unsigned j=0;j<i;j++) assert(memcmp(frames[j],frame,sizeof(frame))!=0);
  }
  for(unsigned i=0;i<4;i++) { draw(i); assert(memcmp(frames[i],frame,sizeof(frame))==0); }
  address=0x7A; draw(0); assert(memcmp(frames[0],frame,sizeof(frame))==0);
  SSD1306_DispBK(address,NoInvert); Screen_DrawRadio(); ssd1306_UpdateScreen();
  uint8_t normal[1024]; memcpy(normal,frame,sizeof(frame));
  error=3;
  SSD1306_DispBK(address,NoInvert); Screen_DrawRadio(); ssd1306_UpdateScreen();
  assert(memcmp(normal,frame,sizeof(frame))!=0); /* visible error state */
  error=0;
  SSD1306_DispBK(address,NoInvert); Screen_DrawRadio(); ssd1306_UpdateScreen();
  assert(memcmp(normal,frame,sizeof(frame))==0);
  SSD1306_DispBK(address,NoInvert); Screen_DrawRadioIntro(); ssd1306_UpdateScreen();
  assert(memcmp(normal,frame,sizeof(frame))!=0 && delays==0);

  const struct { const char *name; unsigned frequency; } presets[] = { PRESET_ROWS };
  for(unsigned i=0;i<sizeof(presets)/sizeof(presets[0]);i++) {
    station_name=presets[i].name;
    for(int offset=-100;offset<=100;offset+=100) {
      station_frequency=presets[i].frequency+offset;
      station_divider=(offset==0) ? 0xFFFF : 0;
      for(error=0;error<4;error++) {
        SSD1306_DispBK(address,NoInvert);
        Screen_DrawRadio(); ssd1306_UpdateScreen();
      }
    }
  }
  for (unsigned failed=1; failed<8; ++failed) {
    SSD1306_DispBK(address,NoInvert);
    Screen_DrawCalibrationWarning(failed);
    ssd1306_UpdateScreen();
    assert(pixels(0,2,128,18)>0 && pixels(0,21,128,18)>0);
    assert(pixels(0,42,128,10)>0);
    if ((failed & ANALOG_CAL_ADC1) && (failed & (ANALOG_CAL_DAC_CH1 | ANALOG_CAL_DAC_CH2)))
      assert(pixels(0,53,128,10)>0);
    if (failed==ANALOG_CAL_DAC_CH1) memcpy(frames[0],frame,sizeof(frame));
    if (failed==ANALOG_CAL_DAC_CH2) assert(memcmp(frames[0],frame,sizeof(frame))!=0);
  }
  station_divider=1;
  SSD1306_DispBK(address,NoInvert);
  Screen_DrawRadio();
  ssd1306_UpdateScreen();
  memcpy(frames[2],frame,sizeof(frame));
  const uint16_t ports[2] = {0x0080,0x0100};
  SSD1306_DispBK(address,NoInvert);
  Screen_DrawPCF(ports,3,0,NULL,2048,1);
  ssd1306_UpdateScreen();
  assert(pixels(0,23,22,18)>0 && pixels(27,23,22,18)>0);
  assert(pixels(79,23,22,18)>0 && pixels(106,23,22,18)>0);
  assert(pixels(22,23,5,18)==0 && pixels(101,23,5,18)==0);
  assert(pixels(49,23,30,18)==0);
  assert_text(0,4,"PLL",7,0);
  assert(pixels(21,2,23,12)==0);
  assert(pixels(44,2,8,1)==4 && pixels(76,13,8,1)==6);
  assert(pixels(55,12,2,2)==4);
  assert(pixels(83,2,4,12)==0);
  assert_text(86,6,"V",7,0);
  assert(pixels(0,14,128,10)==0);
  assert(pixels(3,49,1,1)==1 && pixels(124,49,1,1)==0);
  assert(pixels(3,60,1,1)==0 && pixels(124,60,1,1)==1);
  for (unsigned y=46; y<=57; y+=11) {
    assert(pixels(62,y,1,7)>0 && pixels(65,y,1,7)>0);
    assert(pixels(63,y,2,7)==0 && pixels(127,y,1,7)>0);
  }
  /* The filled and hollow markers match Radio FM pixel for pixel. */
  for (unsigned row=0; row<7; ++row)
    for (unsigned x=0; x<16; ++x)
      assert(pixels(x,46+row,1,1)==((frames[2][3*128+x] >> row) & 1));
  assert(pixels(106,41,22,1)==22);
  assert(pixels(0,53,128,4)==0 && pixels(0,63,128,1)>0);
  SSD1306_DispBK(address,NoInvert);
  Screen_DrawPCF(ports,0,1,NULL,0,0);
  ssd1306_UpdateScreen();
  assert(pixels(48,7,32,1)==16 && pixels(48,8,32,1)==0);
  assert(pixels(0,41,22,1)==22);
  assert(pixels(0,14,128,10)>0);
  SSD1306_DispBK(address,NoInvert);
  Screen_DrawPCF(ports,0,0,NULL,4095,1);
  ssd1306_UpdateScreen();
  /* Full-scale reads 16.000 V, with the six characters centered. */
  assert(pixels(40,2,8,1)==1 && pixels(48,2,8,1)==3);
  assert(pixels(59,12,2,2)==4);
  assert(pixels(64,13,8,1)==2 && pixels(72,13,8,1)==2 && pixels(80,13,8,1)==2);
  assert_text(90,6,"V",7,0);
  const uint16_t startup_ports[2] = {0x6463,0x6463};
  SSD1306_DispBK(address,NoInvert);
  Screen_DrawPCF(startup_ports,0,0,NULL,2048,1);
  ssd1306_UpdateScreen();
  memcpy(frames[0],frame,sizeof(frame));
  SSD1306_DispBK(address,NoInvert);
  SSD1306_Txt(0,23,"63",Font_11x18,NoInvert);
  SSD1306_Txt(27,23,"64",Font_11x18,NoInvert);
  SSD1306_Txt(79,23,"63",Font_11x18,NoInvert);
  SSD1306_Txt(106,23,"64",Font_11x18,NoInvert);
  ssd1306_UpdateScreen();
  assert(memcmp(frame+3*128,frames[0]+3*128,2*128)==0);
  const uint32_t pcf_hz[2] = {123456,7890};
  SSD1306_DispBK(address,NoInvert);
  Screen_DrawPCF(startup_ports,0,0,pcf_hz,2048,1);
  ssd1306_UpdateScreen();
  assert_text(49,51,"Hz",7,0);
  assert_text(113,51,"Hz",7,0);
  assert(pixels(49,44,14,7)==0 && pixels(113,44,14,7)==0);
  assert(pixels(0,44,8,8)>0 && pixels(80,44,32,8)>0);
  assert(pixels(8,57,40,5)>0 && pixels(80,57,32,5)>0);
  assert(pixels(0,42,128,2)==0 && pixels(0,62,128,2)==0);
  const uint32_t equal_hz[2] = {957,957};
  SSD1306_DispBK(address,NoInvert);
  Screen_DrawPCF(startup_ports,0,0,equal_hz,2048,1);
  ssd1306_UpdateScreen();
  for (unsigned x=23; x<=87; x+=64) {
    assert(pixels(x,45,41,2)==82 && pixels(x,59,41,2)==82);
    assert(pixels(x,47,2,12)==24 && pixels(x+39,47,2,12)==24);
    assert(pixels(x-1,45,1,16)==0);
    assert(pixels(x+2,47,37,12)<37*12);
    assert_text(x+26,51,"Hz",7,1);
  }
  const uint32_t equal_full_hz[2] = {999999,999999};
  SSD1306_DispBK(address,NoInvert);
  Screen_DrawPCF(startup_ports,0,0,equal_full_hz,2048,1);
  ssd1306_UpdateScreen();
  assert(pixels(0,45,128,2)==256 && pixels(0,59,128,2)==256);
  assert(pixels(0,47,2,12)==24 && pixels(126,47,2,12)==24);
  const uint32_t both_zero_hz[2] = {0,0};
  SSD1306_DispBK(address,NoInvert);
  Screen_DrawPCF(startup_ports,0,0,both_zero_hz,0,1);
  ssd1306_UpdateScreen();
  assert(pixels(0,45,128,2)==0 && pixels(0,59,128,2)==0);
  assert_text(49,51,"Hz",7,0);
  assert_text(113,51,"Hz",7,0);
  const uint32_t zero_hz[2] = {0, 10010};
  SSD1306_DispBK(address,NoInvert);
  Screen_DrawPCF(startup_ports,0,0,zero_hz,2048,1);
  ssd1306_UpdateScreen();
  for (unsigned y=49; y<=56; ++y) {
    assert(pixels(41,y,1,1)==1 && pixels(46,y,1,1)==1);
    assert(pixels(42,y,4,1)==0);
  }
  for (unsigned y=46; y<62; ++y)
    for (unsigned x=0; x<4; ++x)
      assert(pixels(40+x,y,1,1)==pixels(47-x,y,1,1));
  /* Verify that all timed face frames fit and the key poses visibly differ. */
  for (unsigned i=0; i<=40; ++i) {
    SSD1306_DispBK(address,NoInvert);
    Screen_DrawFace(i);
    ssd1306_UpdateScreen();
    assert(pixels(28,4,55,57)>0);
    assert(pixels(30,2,50,10)>50); /* Lit strands in the hair. */
    if (i==0) memcpy(frames[0],frame,sizeof(frame));
    if (i==3 || i==6 || i==9 || i==12) {
      const uint8_t *previous = i==3 ? frames[0] : frames[1];
      assert(memcmp(previous,frame,sizeof(frame))!=0);
      memcpy(frames[1],frame,sizeof(frame));
    }
    if (i==14 || i==20) {
      const uint8_t *smile = frames[1]+3*128;
      const uint8_t *eyes = frame+3*128;
      assert((memcmp(smile+37,eyes+37,18)!=0)==(i==14));
      assert((memcmp(smile+56,eyes+56,18)!=0)==(i==20));
    }
    if (i==27) {
      assert(pixels(87,42,11,9)>0);
      for (unsigned y=0; y<64; ++y) for (unsigned x=0; x<86; ++x) {
        if (x>=44 && x<67 && y>=40 && y<54) continue;
        unsigned byte=(y/8)*128+x;
        assert(((frame[byte]^frames[0][byte]) & (1U<<(y%8)))==0);
      }
    }
    if (i==40) assert(pixels(111,18,11,9)>0);
  }
  puts("PASS: six ADC values, two frequencies and two DAC rows, selection, edges, demos, PCF editor, face animation, 24 FM presets/tuning/errors, I2C warnings and OLED recovery, no clipping");
}
'''
    (out/'test.c').write_text(harness.replace('PRESET_ROWS', presets))
    subprocess.run(['cc','-std=gnu11','-Wall','-Wextra','-Werror',str(out/'screens.c'),str(out/'ssd1306.c'),str(out/'fonts.c'),str(out/'test.c'),'-o',str(out/'test')],check=True)
    subprocess.run([str(out/'test')],check=True)
