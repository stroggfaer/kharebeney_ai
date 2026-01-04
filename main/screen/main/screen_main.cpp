#include "screen_main.h"
#include "../../characters/pico/render_pico.h"
#include "../core/kharebeney_agent.h"
#include "../fonts/icons.h"
#include "../fonts/font8x8_basic.h"
#include "../fonts/Roboto_6x6.h"
#include "ssd1306.h"
#include "../display.h"
#include "../lib/utlis.h"
#include <stdio.h>

extern KharebeneyAgent* agent;

void draw_screen_main(SSD1306_t* oled) {
    // printf("DRAW_MAIN: called\n");
    clear_screen_center(oled);
    // Use central wrapper for characters
    draw_character_on_main_screen(oled);
} 

void handle_main_interaction(int x, int y) {
    // Пока ничего не делаем
}