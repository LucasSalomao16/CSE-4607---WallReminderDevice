#pragma once
#include "font5x7.h"
#include "canvas.h"

struct TextLayout {
    char lines[8][11]; // 10 characters per line plus null terminating character 
    int lineCount;
};

void layoutText(const char* text, TextLayout& layout);