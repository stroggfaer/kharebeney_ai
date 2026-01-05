#include "screen_toilet.h"
#include "../core/kharebeney_agent.h"
#include "../fonts/icons.h"
#include "ssd1306.h"
#include "../display.h"
#include "../lib/utlis.h"
#include "../lib/dictionary_text.h"
#include <esp_timer.h>

extern KharebeneyAgent* agent;

static bool action_done = false;
static uint64_t action_since_ms = 0;

void screen_toilet_init() {
    action_done = false;
}

void draw_screen_toilet(SSD1306_t* oled) {
    clear_screen_center(oled);
    ssd1306_display_text(oled, 0, "Toilet", 6, false);

    if (!action_done) {
        if (agent->has_poop()) {
            ssd1306_display_text_small(oled, 3, 0, "Press B to clean", 16, false, false);
        } else {
            ssd1306_display_text_small(oled, 3, 0, dict_get("action_nothing_to_clean"), 16, false, false);
        }
    } else {
        ssd1306_display_text(oled, 3, dict_get("action_cleaned"), 7, false);
    }

    ssd1306_show_buffer(oled);
}

void handle_screen_toilet_input(char button) {
    if (button == 'B' && !action_done) {
        if (agent->has_poop()) {
            agent->clean_poop();
            action_done = true;
            action_since_ms = esp_timer_get_time() / 1000;
        } else {
            // show 'nothing to clean' and exit in 2s
            action_done = true;
            action_since_ms = esp_timer_get_time() / 1000;
        }
    }
}

bool screen_toilet_update(long now_ms) {
    if (action_done) {
        long now = esp_timer_get_time() / 1000;
        if (now - action_since_ms > 2000) return true; // close after 2s
    }
    return false;
}