#ifndef RENDER_TEMPLATE_H
#define RENDER_TEMPLATE_H

#include "ssd1306.h"

/**
 * @brief Render template character
 *
 * API contract for characters:
 * - <name>_init()
 * - <name>_reset()
 * - <name>_clear(SSD1306_t* oled)
 * - render_<name>(SSD1306_t* oled)
 */

void render_template(SSD1306_t* oled);

void template_init();
void template_reset();
void template_clear(SSD1306_t* oled);

#endif // RENDER_TEMPLATE_H
