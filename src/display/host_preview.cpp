#include <iostream>
#include "canvas.h"
#include "draw_text.h"
#include "text_layout.h"

// to verify that the text parsing functions work as expected  

void printCanvas(const Canvas& canvas) {
    for(int i = 0; i < DISPLAY_HEIGHT; i++) {
        for(int j = 0; j < DISPLAY_WIDTH; j++) {
            if(canvas.getPixel(i, j) != 0) {
                std::cout << "*";
            }
            else {
                std::cout << ".";
            }
        }
        std::cout << std::endl;
    }
}

void test_layout() {
    TextLayout layout;

    const char* text = "Remember to charge the device";

    layoutText(text, layout);

    for (int i = 0; i < layout.lineCount; i++) {
        std::cout << i << ": [" << layout.lines[i] << "]\n";
    }
    Canvas canvas;
    canvas.clear(0);
    drawLayout(canvas, 0, 0, layout, 0x00FFFFFF);
    printCanvas(canvas);

}

int main() {

    test_layout();
}