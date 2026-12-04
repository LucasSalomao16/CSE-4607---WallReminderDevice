#include "hub75.h"

// Short pause so CLK/LAT pulses are long enough to survive jumper wires.
// At 150 MHz, back-to-back gpio_put() gives pulses of only a few ns.
static inline void pulse_delay() {
    busy_wait_at_least_cycles(8);   // ~55 ns at 150 MHz
}


// helper function to initialize all the pins, just what we had before but tuffer
static void init_out(uint pin, bool value) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_OUT);
    gpio_put(pin, value);
}

void hub75_init(const Hub75Pins& pins) {
    init_out(pins.r1, 0);
    init_out(pins.g1, 0);
    init_out(pins.b1, 0);
    init_out(pins.r2, 0);
    init_out(pins.g2, 0);
    init_out(pins.b2, 0);
    init_out(pins.a, 0);
    init_out(pins.b, 0);
    init_out(pins.c, 0);
    init_out(pins.d, 0);
    init_out(pins.clk, 0);
    init_out(pins.lat, 0);
    init_out(pins.oe, 1);   // active low: start with the display off
}

// a, b, c, d signals represent a 4 bit binary number which select the row pair 
// dcba (d is msb)
void hub75_select_row(const Hub75Pins& pins, uint row) {
    gpio_put(pins.a, row & 1);
    gpio_put(pins.b, (row >> 1) & 1);
    gpio_put(pins.c, (row >> 2) & 1);
    gpio_put(pins.d, (row >> 3) & 1);
}


void hub75_write_pixel(const Hub75Pins& pins, uint32_t upper_color, uint32_t lower_color) {
    // any non-zero byte in a channel = that LED on (no PWM brightness yet)
    gpio_put(pins.r1, (upper_color >> 16) & 0xFF); // upper 8 bits are red
    gpio_put(pins.g1, (upper_color >> 8) & 0xFF); // middle 8 bits are green
    gpio_put(pins.b1, upper_color & 0xFF); // lower 8 bits are blue 

    gpio_put(pins.r2, (lower_color >> 16) & 0xFF);
    gpio_put(pins.g2, (lower_color >> 8) & 0xFF);
    gpio_put(pins.b2, lower_color & 0xFF);
    pulse_delay();            // data setup time before the rising edge

    gpio_put(pins.clk, 1); // panel reads data on rising edge of the clock 
    pulse_delay();
    gpio_put(pins.clk, 0);
}

// writes a pair of rows 
void hub75_write_row(const Hub75Pins& pins, const uint32_t upper[64], const uint32_t lower[64]) {
    for (int i = 0; i < 64; i++) {
        hub75_write_pixel(pins, upper[i], lower[i]);
    }
}

// on the clock pulse, pixel data is shifted to panel's internal registers, latching shifts the data to output registers
void hub75_latch(const Hub75Pins& pins) {
    gpio_put(pins.lat, 1);
    pulse_delay();
    gpio_put(pins.lat, 0);
}

void hub75_display_row_pair(const Hub75Pins& pins, uint row, const uint32_t upper[64], const uint32_t lower[64]) {
    gpio_put(pins.oe, 1);          // display off while changing rows
    hub75_select_row(pins, row);
    hub75_write_row(pins, upper, lower);
    hub75_latch(pins);
    gpio_put(pins.oe, 0);          // display on
    sleep_us(500);                 // 500 us per row pair -> 16 * 0.5 ms = 8 ms/frame (~125 Hz)
    gpio_put(pins.oe, 1);          // display off 
}

// display all rows 
void hub75_refresh(const Hub75Pins& pins, const uint32_t image[32][64]) {
    for (uint i = 0; i < 16; i++) {
        hub75_display_row_pair(pins, i, image[i], image[i + 16]);
    }
}

// Reads straight from the canvas. The old version copied into a local
// uint32_t[32][64] (8 KB) on a 2 KB stack, which overflows.
void hub75_draw_canvas(const Hub75Pins& pins, const Canvas& canvas) {
    for (uint row = 0; row < 16; row++) {
        gpio_put(pins.oe, 1);
        hub75_select_row(pins, row);
        for (int col = 0; col < 64; col++) {
            hub75_write_pixel(pins, canvas.getPixel(row, col), canvas.getPixel(row + 16, col));
        }
        hub75_latch(pins);
        gpio_put(pins.oe, 0);
        sleep_us(500);
        gpio_put(pins.oe, 1);
    }
}