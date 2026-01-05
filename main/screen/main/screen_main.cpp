#include "screen_main.h"
#include "../../characters/pico/render_pico.h"
#include "../core/kharebeney_agent.h"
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