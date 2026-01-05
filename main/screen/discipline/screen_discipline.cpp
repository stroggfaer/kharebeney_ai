#include "screen_discipline.h"
#include "../core/kharebeney_agent.h"
#include "../fonts/icons.h"
#include "ssd1306.h"
#include "../display.h"
#include "../lib/utlis.h"
#include "../lib/dictionary_text.h"

extern KharebeneyAgent* agent;

void screen_discipline_init() {
    // noop - initialized on demand in handlers
}

static const char* option_list[] = {"Punish", "Praise"};
static int opt_selected = 0;
static bool action_done = false;
static uint64_t action_since_ms = 0;

void draw_screen_discipline(SSD1306_t* oled) {
    clear_screen_center(oled);
    ssd1306_display_text(oled, 0, "Discipline", 9, false);

    if (!action_done) {
        for (int i = 0; i < 2; ++i) {
            int page = 3 + i;
            char buf[32];
            if (i == opt_selected) snprintf(buf, sizeof(buf), "> %s", option_list[i]);
            else snprintf(buf, sizeof(buf), "  %s", option_list[i]);
            ssd1306_display_text_small(oled, page, 0, buf, strlen(buf), false, false);
        }
    } else {
        if (opt_selected == 0) ssd1306_display_text(oled, 3, dict_get("action_punished"), 12, false);
        else ssd1306_display_text(oled, 3, dict_get("action_praised"), 12, false);
    }

    ssd1306_show_buffer(oled);
}

void handle_screen_discipline_input(char button) {
    if (action_done) return;
    if (button == 'A') {
        opt_selected = (opt_selected + 1) % 2;
    } else if (button == 'B') {
        if (opt_selected == 0) agent->punish();
        else agent->praise();
        action_done = true;
        action_since_ms = esp_timer_get_time() / 1000;
    }
}

bool screen_discipline_update(long now_ms) {
    if (action_done) {
        long now = esp_timer_get_time() / 1000;
        if (now - action_since_ms > 2000) return true;
    }
    return false;
}
