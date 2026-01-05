#ifndef SCREEN_TOILET_H
#define SCREEN_TOILET_H

#include "ssd1306.h"

void draw_screen_toilet(SSD1306_t* oled);
void screen_toilet_init();
void handle_screen_toilet_input(char button);
bool screen_toilet_update(long now_ms);

#endif