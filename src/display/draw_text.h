#pragma once
#include <cstdint>
#include "canvas.h"
#include "text_layout.h"


void drawChar(Canvas& canvas, int row, int col, char c, uint32_t color);

void drawString(Canvas& canvas, int row, int col, const char* text, uint32_t color);

void drawLayout(Canvas& canvas, int row, int col, TextLayout& layout, uint32_t color);

void drawLayoutCentered(Canvas& canvas, TextLayout& layout, uint32_t color);