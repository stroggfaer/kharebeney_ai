#ifndef SCREEN_FOOD_H
#define SCREEN_FOOD_H

#include "ssd1306.h"

void draw_screen_food(SSD1306_t* oled);
void screen_food_init();
void handle_screen_food_input(char button);
// Called each tick; returns true if the screen wants to close (return to main)
bool screen_food_update(long now_ms);
#endif