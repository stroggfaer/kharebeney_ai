#ifndef RENDER_PICO_H
#define RENDER_PICO_H

#include "ssd1306.h"

void render_pico(SSD1306_t* oled);

// Инициализация и управление анимацией Pico
void pico_init();
void pico_reset();
void pico_clear(SSD1306_t* oled);

#endif // RENDER_PICO_H