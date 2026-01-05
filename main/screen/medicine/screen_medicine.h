#ifndef SCREEN_MEDICINE_H
#define SCREEN_MEDICINE_H

#include "ssd1306.h"

void draw_screen_medicine(SSD1306_t* oled);
void screen_medicine_init();
void handle_screen_medicine_input(char button);
// returns true if screen should close
bool screen_medicine_update(long now_ms);

#endif