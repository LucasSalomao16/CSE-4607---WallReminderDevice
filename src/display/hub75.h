#pragma once 
#include "pico/stdlib.h"
#include "canvas.h"

struct Hub75Pins {
    uint r1 = 0;
    uint g1 = 1;
    uint b1 = 2;
    uint r2 = 3;
    uint g2 = 4;
    uint b2 = 5;
    uint a = 6;
    uint b = 7;
    uint c = 8;
    uint d = 9;
    uint clk = 10;
    uint lat = 11;
    uint oe = 12;
};

void hub75_init(const Hub75Pins& pins);

void hub75_select_row(const Hub75Pins& pins, uint row);

void hub75_write_pixel(const Hub75Pins& pins, uint32_t upper_color, uint32_t lower_color);

void hub75_write_row(const Hub75Pins& pins, const uint32_t upper[64], const uint32_t lower[64]);

void hub75_latch(const Hub75Pins& pins);

void hub75_display_row_pair(const Hub75Pins& pins, uint row, const uint32_t upper[64], const uint32_t lower[64]);

void hub75_refresh(const Hub75Pins& pins, const uint32_t image[32][64]);

void hub75_draw_canvas(const Hub75Pins& pins, const Canvas& canvas);