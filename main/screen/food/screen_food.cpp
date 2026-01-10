#include "screen_food.h"
#include "../core/kharebeney_agent.h"
#include "../fonts/icons.h"
#include "ssd1306.h"
#include "../display.h"
#include "../lib/utlis.h"
#include "../lib/dictionary_text.h"
#include <esp_timer.h>

extern KharebeneyAgent* agent;

static const char* food_list[] = {"tea", "kasha", "soup", "candies"};
static const int food_count = sizeof(food_list) / sizeof(food_list[0]);
static int selected = 0;
static uint64_t last_action_time_ms = 0;
static bool show_result = false;
static bool last_result_ok = false;
static uint64_t result_shown_since = 0;

void screen_food_init() {
    selected = 0;
    last_action_time_ms = esp_timer_get_time() / 1000; // ms
    show_result = false;
}

void draw_screen_food(SSD1306_t* oled) {
    clear_screen_center(oled);
    ssd1306_display_text(oled, 0, "Food", 4, false);

    if (!show_result) {
        // Show list
        for (int i = 0; i < food_count; ++i) {
            int page = 2 + i; // vertical placement
            char buf[32];
            if (i == selected) snprintf(buf, sizeof(buf), "> %s", food_list[i]);
            else snprintf(buf, sizeof(buf), "  %s", food_list[i]);
            ssd1306_display_text_small(oled, page, 0, buf, strlen(buf), false, false);
        }
    } else {
        // Show result
        if (last_result_ok) ssd1306_display_text(oled, 3, dict_get("action_ate"), 4, false);
        else ssd1306_display_text(oled, 3, dict_get("action_refused"), 10, false);
    }

    ssd1306_show_buffer(oled);
}

void handle_screen_food_input(char button) {
    last_action_time_ms = esp_timer_get_time() / 1000;

    if (show_result) return; // ignore while showing result

    if (button == 'A') {
        selected = (selected + 1) % food_count;
    } else if (button == 'B') {
        // Confirm selection
        const char* f = food_list[selected];
        bool ok = agent->offer_food(f);
        show_result = true;
        last_result_ok = ok;
        result_shown_since = esp_timer_get_time() / 1000;
        ESP_LOGI("FOOD", "offer_food called for %s → accepted=%d", f, ok);
    }
}

// returns true if wants to close
bool screen_food_update(long now_ms) {
    long now = esp_timer_get_time() / 1000;
    if (!show_result) {
        // Auto-return after 10s
        if (now - last_action_time_ms > 10000) {
            return true;
        }
        return false;
    } else {
        // After showing result for 2s return to main
        if (now - result_shown_since > 2000) return true;
        return false;
    }
}
