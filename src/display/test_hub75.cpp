// Standalone HUB75 panel test for the Pico 2 W.
// Built as its own executable (hub75test) so the panel can be tested
// without the FSM, Wi-Fi, PIR or buttons. Flash hub75test.uf2, open the
// serial monitor, and watch which stage works.
#include <cstdio>
#include "pico/stdlib.h"
#include "canvas.h"
#include "hub75.h"
#include "draw_text.h"

static Canvas canvas;              // 8 KB: must NOT live on the 2 KB stack
static const Hub75Pins PINS{};     

int main() {
    stdio_init_all();
    hub75_init(PINS);
    sleep_ms(3000);            

    // ---- Stage 1: raw wiring test, no canvas, no multiplexing ----
    // Row 0 only, red only (lower half off) to keep current low (~1 A).
    printf("Stage 1: top row (row 0) should be solid RED for 5 s\n");
    gpio_put(PINS.oe, 1);
    hub75_select_row(PINS, 0);
    for (int i = 0; i < 64; i++) hub75_write_pixel(PINS, 0x00FF0000, 0);
    hub75_latch(PINS);
    gpio_put(PINS.oe, 0);
    sleep_ms(5000);
    gpio_put(PINS.oe, 1);

    // ---- Stage 2: full refresh from the canvas ----
    printf("Stage 2: red vertical stripes for 5 s\n");
    canvas.clear(0);
    for (int row = 0; row < DISPLAY_HEIGHT; row++)
        for (int col = 0; col < DISPLAY_WIDTH; col += 2)
            canvas.setPixel(row, col, 0x00FF0000);
    absolute_time_t end = make_timeout_time_ms(5000);
    while (absolute_time_diff_us(get_absolute_time(), end) > 0)
        hub75_draw_canvas(PINS, canvas);

    // ---- Stage 3: text, one line per colour so all 6 data pins get used ----
    printf("Stage 3: text (R/G/B on top half, R/G/B on bottom half)\n");
    canvas.clear(0);
    drawString(canvas, 0,  0, "RED",   0x00FF0000);
    drawString(canvas, 8,  0, "GREEN", 0x0000FF00);
    drawString(canvas, 16, 0, "BLUE",  0x000000FF);
    drawString(canvas, 24, 0, "HELLO", 0x00FFFFFF);
    while (true) hub75_draw_canvas(PINS, canvas);   // panel must be refreshed forever
}