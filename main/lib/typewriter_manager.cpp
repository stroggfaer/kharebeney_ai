#include "typewriter_manager.h"
#include <string.h>
#include <stdlib.h>
#include "ssd1306.h"
#include "utlis.h"
#include <esp_timer.h>

static char* s_text = NULL;
static int s_page = 2;
static int s_x = 0;
static int s_typing_speed_ms = 200; // Default to slower, retro-style (ms per char)
static int s_typing_pos = 0; // how many chars have been typed
static bool s_is_typing = false;
static int64_t s_started_us = 0; // microsecond start time

// Scrolling (marquee) state
static bool s_is_scrolling = false;
static int s_scroll_x = 0; // current pixel offset relative to s_x
static int s_scroll_speed_ms = 50; // milliseconds per pixel step
static int64_t s_last_scroll_us = 0;
static int s_scroll_text_pixel_width = 0;
static int s_scroll_visible_width = 0;
static int s_scroll_pause_ms = 800; // pause when wrap occurs
static bool s_force_right_align = false; // when text fits, right-align instead of scrolling

void typewriter_manager_init() {
    // nothing for now
}

void typewriter_manager_start(SSD1306_t* oled, const char* text, int page, int x_offset, int typing_speed_ms) {
    if (!text || !oled) return;

    // If same text (typing or already shown), do nothing — prevents restarting every frame
    if (s_text && strcmp(s_text, text) == 0 && s_is_typing) return;

    if (s_text) { free(s_text); s_text = NULL; }
    s_text = strdup(text);
    s_page = page;
    s_x = x_offset;
    s_typing_speed_ms = typing_speed_ms > 0 ? typing_speed_ms : s_typing_speed_ms;
    s_typing_pos = 0;
    s_is_typing = true;
    s_is_scrolling = false;
    s_force_right_align = false;
    s_started_us = esp_timer_get_time();
}

void typewriter_manager_start_scroll(SSD1306_t* oled, const char* text, int page, int x_offset, int speed_ms) {
    if (!text || !oled) return;

    // If same text already scrolling, do nothing
    if (s_text && strcmp(s_text, text) == 0 && s_is_scrolling) return;

    if (s_text) { free(s_text); s_text = NULL; }
    s_text = strdup(text);
    s_page = page;
    s_x = x_offset;
    s_is_scrolling = true;
    s_is_typing = false;
    s_force_right_align = false;

    int len = strlen(s_text);
    s_scroll_text_pixel_width = len * 6; // 6 px per char for small font
    s_scroll_visible_width = 128 - s_x;
    s_scroll_speed_ms = speed_ms > 0 ? speed_ms : s_scroll_speed_ms;
    s_last_scroll_us = esp_timer_get_time();

    // If text fits, show it right-aligned rather than scrolling
    if (s_scroll_text_pixel_width <= s_scroll_visible_width) {
        s_is_scrolling = false;
        s_force_right_align = true;
        s_typing_pos = len; // ensure full text is shown by draw
    } else {
        // start from just off the right edge
        s_scroll_x = s_scroll_visible_width;
    }
}

void typewriter_manager_draw(SSD1306_t* oled) {
    if (!oled || !s_text) return;

    int len = strlen(s_text);

    if (s_is_scrolling) {
        int64_t now_us = esp_timer_get_time();

        // advance scroll by 1 pixel every s_scroll_speed_ms
        if (now_us - s_last_scroll_us >= (int64_t)s_scroll_speed_ms * 1000LL) {
            s_scroll_x -= 1;
            s_last_scroll_us = now_us;
            // when text fully left, wrap and pause
            if (s_scroll_x < -s_scroll_text_pixel_width) {
                s_scroll_x = s_scroll_visible_width; // reset to right side
                s_last_scroll_us = now_us + (int64_t)s_scroll_pause_ms * 1000LL; // pause
            }
        }

        // Clear horizontal area where text lives (from s_x to end)
        for (int p = s_page; p <= s_page; p++) {
            for (int x = s_x; x < 128; x++) {
                oled->_page[p]._segs[x] = 0;
            }
        }

        // Draw text at pixel position s_x + s_scroll_x
        ssd1306_display_text_box1(oled, s_page, s_x + s_scroll_x, s_text, len, len, false, 0);
        return;
    }

    // If right-align mode is forced (text fits), compute right-aligned x
    if (s_force_right_align) {
        int text_px = len * 8;
        int x = s_x + (s_scroll_visible_width - text_px);
        if (x < s_x) x = s_x;
        ssd1306_display_text_box1(oled, s_page, x, s_text, len, len, false, 0);

        // Keep cursor behavior disabled for right-aligned static text
        return;
    }

    // Typing mode (existing behavior)
    if (s_is_typing) {
        int64_t now_us = esp_timer_get_time();
        int64_t elapsed_us = now_us - s_started_us;
        int64_t per_char_us = (int64_t)s_typing_speed_ms * 1000LL;
        int chars = per_char_us > 0 ? (int)(elapsed_us / per_char_us) : len;
        if (chars > len) chars = len;
        s_typing_pos = chars;
        if (s_typing_pos >= len) s_is_typing = false; // finished typing
    }

    int display_len = s_typing_pos;
    if (display_len > len) display_len = len;

    // Draw the substring each frame to make it persistent after center clears
    if (display_len > 0) {
        char buf[128];
        int tocopy = display_len < (int)sizeof(buf)-1 ? display_len : sizeof(buf)-1;
        strncpy(buf, s_text, tocopy);
        buf[tocopy] = '\0';
        ssd1306_display_text_box1(oled, s_page, s_x, buf, tocopy, tocopy, false, 0);
    }

    // Draw cursor (vertical line) at the end — keep visible while typing
    int cursor_x = s_x + display_len * 8;
    int cursor_y0 = s_page * 8;
    int cursor_y1 = cursor_y0 + 7;
    if (cursor_x < 128) {
        for (int y = cursor_y0; y <= cursor_y1; y++) {
            int page_idx = y / 8;
            int bit = y % 8;
            oled->_page[page_idx]._segs[cursor_x] |= (1 << bit);
        }
    }
}

void typewriter_manager_clear() {
    if (s_text) { free(s_text); s_text = NULL; }
    s_typing_pos = 0;
    s_is_typing = false;
    s_started_us = 0;
    s_is_scrolling = false;
    s_force_right_align = false;
}