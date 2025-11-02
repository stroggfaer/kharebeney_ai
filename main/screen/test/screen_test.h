#ifndef SCREEN_TEST_H
#define SCREEN_TEST_H

#include "ssd1306.h"

void draw_screen_test(SSD1306_t* oled);
void handle_test_interaction(int btnA, int btnB, int btnC);

#endif