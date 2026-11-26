#pragma once 
#include "pico/stdlib.h"
#include "canvas.h"

struct Hub75Pins {
    0,  // r1
    1,  // g1
    2,  // b1
    3,  // r2
    4,  // g2
    5,  // b2
    6,  // a
    7,  // b
    8,  // c
    9,  // d
    10, // clk
    11, // lat
    12  // oe
};

void hub75_init(const Hub75Pins& pins);

void hub75_select_row(const Hub75Pins& pins, uint row);

void hub75_write_pixel(const Hub75Pins& pins, uint32_t upper_color, uint32_t lower_color);

void hub75_write_row(const Hub75Pins& pins, const uint32_t upper[64], const uint32_t lower[64]);

void hub75_latch(const Hub75Pins& pins);

void hub75_display_row_pair(const Hub75Pins& pins, uint row, const uint32_t upper[64], const uint32_t lower[64]);

void hub75_refresh(const Hub75Pins& pins, const uint32_t image[32][64]);

void hub75_draw_canvas(const Hub75Pins& pins, const Canvas& canvas);