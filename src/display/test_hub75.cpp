#include "canvas.h"
#include "hub75.h"

int main() {
    Canvas canvas;
    canvas.clear(0);
    
    for(int row = 0; row < DISPLAY_HEIGHT; row++) {
        for(int col = 0; col < DISPLAY_WIDTH; col++) {
            if(col % 2 == 0) {
                canvas.setPixel(row, col, 0x00FF0000);
            }
        }
    }
    return 0;
}