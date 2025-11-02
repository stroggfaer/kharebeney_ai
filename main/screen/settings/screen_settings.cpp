#include "screen_settings.h"
#include "../fonts/icons.h"
#include "ssd1306.h"
#include "../display.h"
#include "../lib/utlis.h"

void draw_screen_settings(SSD1306_t* oled) {
    clear_screen_center(oled);

    // Отображаем настройки
    ssd1306_display_text(oled, 2, "Settings", 8, false);
    ssd1306_display_text(oled, 3, "Version 1.0.6", 13, false);

    ssd1306_show_buffer(oled);
}

void handle_settings_interaction(int x, int y) {
    // Пока ничего не делаем
}