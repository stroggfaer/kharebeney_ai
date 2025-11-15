#include "screen_main.h"
#include "../core/kharebeney_agent.h"
#include "../fonts/icons.h"
#include "../fonts/font8x8_basic.h"
#include "../fonts/Roboto_6x6.h"
#include "ssd1306.h"
#include "../display.h"
#include "../lib/utlis.h"

extern KharebeneyAgent* agent;

void draw_screen_main(SSD1306_t* oled) {
    clear_screen_center(oled);

   // Примеры использования разных размеров шрифтов:

   // 1. Стандартный шрифт 8x8 (масштаб 1x) - "Hello World" в строке 1
  // ssd1306_display_text(oled, 1, "Hello World", 11, false);

   // 2. Масштабированный шрифт 2x - "Hello World" в строках 3-4
   //ssd1306_display_text_scaled(oled, 3, "Hello World", 11, false, 0);

    // 3. Увеличенный шрифт 3x - "Hello World" в строках 5-7
     // ssd1306_display_text_x3(oled, 3, "12:23", 8, false);
     // Убираем вызов ssd1306_show_buffer(oled) из этой функции,
     // так как обновление буфера будет происходить в menu_draw
    //  ssd1306_display_text_small(oled, 3, "Hello World", -1, false);
     ssd1306_display_text_medium(oled, 3, "A", 1, false);
   
}

void handle_main_interaction(int x, int y) {
    // Пока ничего не делаем
}