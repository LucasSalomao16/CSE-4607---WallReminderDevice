#include "text_layout.h"
#include <string.h>

// breaking up a string into lines based on length, each line can only be 10 characters long 

void layoutText(const char* text, TextLayout& layout) {
    int pos = 0;
    int line = 0;
    layout.lineCount = 0;
    int length = strlen(text);

    while(pos < length) {
        int charsCopied = 0;
        while(text[pos] != '\0' && text[pos] == ' ') {
                pos++;
        }

        if (pos >= length) {
            break;
        }

        if(pos + 9 >= length) {
            
            for(int i = 0; i < length - pos; i++) {
                layout.lines[line][i] = text[pos + i];
                charsCopied++;
            }
            layout.lines[line][charsCopied] = '\0'; 
            pos += (length - pos);  
        }
        else if (text[pos + 10] == ' ') {
            
            for(int i = 0; i < 10; i++) {
                layout.lines[line][i] = text[pos + i];
                charsCopied++;
            }
            layout.lines[line][charsCopied] = '\0'; 
            pos += 11;
        }
        else {
            int space = -1;
            for(int i = 9; i >= 0; i--) {
                if(text[pos + i] == ' ') {
                    space = i;
                    break;
                }
            }
            if(space > -1) {
                for(int i = 0; i < space; i++) {
                    layout.lines[line][i] = text[pos + i];
                    charsCopied++;
                }
                layout.lines[line][charsCopied] = '\0'; 
                pos += space + 1;
            }
            else {
                for(int i = 0; i < 10; i++) {
                    layout.lines[line][i] = text[pos + i];
                    charsCopied++;
                }
                layout.lines[line][charsCopied] = '\0'; 
                pos += 10;
            }

        }

        line++;
        if(line > 9) {
            break;
        }
    }
    layout.lineCount = line;
    
}