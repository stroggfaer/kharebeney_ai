#include "screen_medicine.h"
#include "../core/kharebeney_agent.h"
#include "../fonts/icons.h"
#include "ssd1306.h"
#include "../display.h"
#include "../lib/utlis.h"
#include "../lib/dictionary_text.h"
#include <esp_timer.h>

extern KharebeneyAgent* agent;

static bool in_progress = false;
static int progress = 0; // 0..100
static uint64_t progress_start_ms = 0;
static uint64_t result_since_ms = 0;
static bool result_shown = false;

void screen_medicine_init() {
    in_progress = false;
    progress = 0;
    result_shown = false;
}

void draw_screen_medicine(SSD1306_t* oled) {
    clear_screen_center(oled);
    ssd1306_display_text(oled, 0, "Medicine", 8, false);

    if (!in_progress && !result_shown) {
        // Show instruction
        ssd1306_display_text_small(oled, 3, 0, "Press B to treat", 14, false, false);
        if (!agent->needs_treatment()) {
            ssd1306_display_text_small(oled, 4, 0, dict_get("action_not_needed"), 10, false, false);
        }
    } else if (in_progress) {
        // Draw progress bar
        int percent = progress;
        // simple text + small bar
        char buf[32];
        snprintf(buf, sizeof(buf), "Healing: %d%%", percent);
        ssd1306_display_text_small(oled, 3, 0, buf, strlen(buf), false, false);
        // draw bar
        int filled = (percent * 40) / 100;
        for (int x = 44; x < 44 + 40; ++x) {
            oled->_page[4]._segs[x] = (x - 44 < filled) ? 0xFF : 0x00;
        }
    } else if (result_shown) {
        ssd1306_display_text(oled, 3, dict_get("action_healed"), 6, false);
    }

    ssd1306_show_buffer(oled);
}

void handle_screen_medicine_input(char button) {
    if (button == 'B') {
        if (!agent->needs_treatment()) {
            // Show 'not needed' briefly
            result_shown = true;
            result_since_ms = esp_timer_get_time() / 1000;
        } else {
            in_progress = true;
            progress = 0;
            progress_start_ms = esp_timer_get_time() / 1000;
        }
    }
}

bool screen_medicine_update(long now_ms) {
    long now = esp_timer_get_time() / 1000;
    if (in_progress) {
        // increase progress by 20% per 200ms (fast for demo)
        int elapsed = (int)(now - progress_start_ms);
        progress = std::min(100, (elapsed * 100) / 400);
        if (progress >= 100) {
            in_progress = false;
            result_shown = true;
            result_since_ms = now;
            agent->apply_medicine();
        }
        return false;
    }

    if (result_shown) {
        if (now - result_since_ms > 2000) return true; // close after 2s
        return false;
    }

    // nothing happened, close after 10s of inactivity
    // For simplicity, we won't auto-enter treatment; caller will exit screen
    return false;
}