#ifndef TYPEWRITER_MANAGER_H
#define TYPEWRITER_MANAGER_H

#include "ssd1306.h"

// One-line manager that animates typing, keeps final text persistent on screen

void typewriter_manager_init();

// Start typing `text` on `page` at `x_offset` with given typing delay (ms)
// If the same text is already shown, no re-start will occur. New text preempts current.
void typewriter_manager_start(SSD1306_t* oled, const char* text, int page, int x_offset, int typing_speed_ms);

// Start continuous horizontal scrolling (marquee) of `text` on `page` at `x_offset`.
// Scroll speed is pixels per step (lower = slower); pass speed_ms in milliseconds between steps.
// If the text fits the available width, it will be right-aligned instead of scrolling.
void typewriter_manager_start_scroll(SSD1306_t* oled, const char* text, int page, int x_offset, int speed_ms);

// Draw the current (partial or final) text into the oled buffer; call every frame after clear_screen_center()
void typewriter_manager_draw(SSD1306_t* oled);

// Force stop any current typing/scrolling and clear text
void typewriter_manager_clear();

#endif // TYPEWRITER_MANAGER_H
