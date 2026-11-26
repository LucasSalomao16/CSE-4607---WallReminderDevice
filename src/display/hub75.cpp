#include "hub75.h"

void hub75_init(const Hub75Pins& pins) {
    gpio_init(pins.r1);
    gpio_set_dir(pins.r1, GPIO_OUT);
    gpio_put(pins.r1, 0);

    gpio_init(pins.g1);
    gpio_set_dir(pins.g1, GPIO_OUT);
    gpio_put(pins.g1, 0);

    gpio_init(pins.b1);
    gpio_set_dir(pins.b1, GPIO_OUT);
    gpio_put(pins.b1, 0);

    gpio_init(pins.r2);
    gpio_set_dir(pins.r2, GPIO_OUT);
    gpio_put(pins.r2, 0);

    gpio_init(pins.g2);
    gpio_set_dir(pins.g2, GPIO_OUT);
    gpio_put(pins.g2, 0);

    gpio_init(pins.b2);
    gpio_set_dir(pins.b2, GPIO_OUT);
    gpio_put(pins.b2, 0);

    gpio_init(pins.a);
    gpio_set_dir(pins.a, GPIO_OUT);
    gpio_put(pins.a, 0);

    gpio_init(pins.b);
    gpio_set_dir(pins.b, GPIO_OUT);
    gpio_put(pins.b, 0);

    gpio_init(pins.c);
    gpio_set_dir(pins.c, GPIO_OUT);
    gpio_put(pins.c, 0);

    gpio_init(pins.d);
    gpio_set_dir(pins.d, GPIO_OUT);
    gpio_put(pins.d, 0);

    gpio_init(pins.clk);
    gpio_set_dir(pins.clk, GPIO_OUT);
    gpio_put(pins.clk, 0);

    gpio_init(pins.lat);
    gpio_set_dir(pins.lat, GPIO_OUT);
    gpio_put(pins.lat, 0);

    gpio_init(pins.oe);
    gpio_set_dir(pins.oe, GPIO_OUT);
    gpio_put(pins.oe, 1); // active low 
}

void hub75_select_row(const Hub75Pins& pins, uint row) {
    bool a = row & 1;
    bool b = (row >> 1) & 1;
    bool c = (row >> 2) & 1;
    bool d = (row >> 3) & 1;

    gpio_put(pins.a, a);
    gpio_put(pins.b, b);
    gpio_put(pins.c, c);
    gpio_put(pins.d, d);
}

void hub75_write_pixel(const Hub75Pins& pins, uint32_t upper_color, uint32_t lower_color) {
    // extracting which colors channels should be on for a pixel in the upper and lower row 
    bool upper_red = (upper_color >> 16) & 0xFF;
    bool upper_green = (upper_color >> 8) & 0xFF;
    bool upper_blue = upper_color & 0xFF;
    bool lower_red = (lower_color >> 16) & 0xFF;
    bool lower_green = (lower_color >> 8) & 0xFF;
    bool lower_blue = lower_color & 0xFF;

    // setting the r,g,b values for the pixels
    gpio_put(pins.r1, upper_red);
    gpio_put(pins.g1, upper_green);
    gpio_put(pins.b1, upper_blue);
    gpio_put(pins.r2, lower_red);
    gpio_put(pins.g2, lower_green);
    gpio_put(pins.b2, lower_blue);
    
    // pulsing the clock
    gpio_put(pins.clk, 1);
    gpio_put(pins.clk, 0);


}

void hub75_write_row(const Hub75Pins& pins, const uint32_t upper[64], const uint32_t lower[64]) {
    for(int i = 0; i < 64; i++) {
        hub75_write_pixel(pins, upper[i], lower[i]);
    }
}

void hub75_latch(const Hub75Pins& pins) {
    gpio_put(pins.lat, 1);
    gpio_put(pins.lat, 0);
}


void hub75_display_row_pair(const Hub75Pins& pins, uint row, const uint32_t upper[64], const uint32_t lower[64]) {
    gpio_put(pins.oe, 1); // disable the display (active low)

    hub75_select_row(pins, row); // setting a, b, c, d
    hub75_write_row(pins, upper, lower);

    hub75_latch(pins); // transfer the data
    
    gpio_put(pins.oe, 0); // enable the display 
    sleep_us(500); // display for 500 ms 
    gpio_put(pins.oe, 1); // disable the display 

}

void hub75_refresh(const Hub75Pins& pins, const uint32_t image[32][64]) {
    for(int i = 0; i < 16; i++) {
        hub75_display_row_pair(pins, i, image[i], image[i + 16]);
    }
}

void hub75_draw_canvas(const Hub75Pins& pins, const Canvas& canvas) {
    uint32_t pixels[32][64];
    canvas.copyTo(pixels);
    hub75_refresh(pins, pixels);
}