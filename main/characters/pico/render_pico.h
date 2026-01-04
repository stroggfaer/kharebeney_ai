#ifndef RENDER_PICO_H
#define RENDER_PICO_H

#include "ssd1306.h"

void render_pico(SSD1306_t* oled);

// Convenience API: draw character on main screen (wrapper)
void draw_character_on_main_screen(SSD1306_t* oled);

// Link character rendering to agent's emotion system
void character_link_to_emotion_system(struct KharebeneyAgent* agent);

// Инициализация и управление анимацией Pico
void pico_init();
void pico_reset();
void pico_clear(SSD1306_t* oled);

#endif // RENDER_PICO_H