#ifndef SCREEN_STATUS_H
#define SCREEN_STATUS_H

#include "ssd1306.h"

void draw_screen_status(SSD1306_t* oled);
void handle_screen_status_input(char button);
// Reset internal UI state when entering the status screen
void screen_status_init();

#endif