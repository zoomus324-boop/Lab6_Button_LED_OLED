#ifndef SSD1306_H
#define SSD1306_H

#include "main.h"

#define SSD1306_WIDTH     128
#define SSD1306_HEIGHT    64
#define SSD1306_I2C_ADDR  (0x3C << 1)

void SSD1306_Init(void);
void SSD1306_UpdateScreen(void);
void SSD1306_Fill(uint8_t color);

void SSD1306_SetCursor(uint8_t x, uint8_t y);
void SSD1306_WriteChar(char ch);
void SSD1306_WriteString(const char *str);

#endif
