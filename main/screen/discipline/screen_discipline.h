#ifndef SCREEN_DISCIPLINE_H
#define SCREEN_DISCIPLINE_H

#include "ssd1306.h"

void draw_screen_discipline(SSD1306_t* oled);
void screen_discipline_init();
void handle_screen_discipline_input(char button);
bool screen_discipline_update(long now_ms);

#endif