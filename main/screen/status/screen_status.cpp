#include "screen_status.h"
#include "../core/kharebeney_agent.h"
#include "../fonts/icons.h"
#include "ssd1306.h"
#include "../display.h"
#include "../lib/utlis.h"

extern KharebeneyAgent* agent;

static int scroll_offset = 0;
// Reduced visible items to allow extra vertical spacing between rows
const int max_visible_items = 3;
const int total_items = 8;

// Helper: draw simple 1-page high progress bar
static void draw_progress_bar(SSD1306_t* oled, int page, int start_x, int width, int percent) {
    if (page < 0 || page > 7) return;
    int filled = (width * percent) / 100;
    for (int x = start_x; x < start_x + width; ++x) {
        if (x < 0 || x >= 128) continue;
        oled->_page[page]._segs[x] = (x - start_x < filled) ? 0xFF : 0x00;
    }
}

// Simplified function to display state value as text (uses page index, not pixel Y)
void display_state_value(SSD1306_t* oled, int page, const char* label, float value) {
    char buffer[64];
    int percent = (int)(value * 100);
    snprintf(buffer, sizeof(buffer), "%s %3d%%", label, percent);
    ssd1306_display_text_small(oled, page, 0, buffer, strlen(buffer), false, false);
    // Draw a small progress bar at the right side of the screen
    draw_progress_bar(oled, page, 80, 40, percent);
}

void draw_screen_status(SSD1306_t* oled) {
    clear_screen_center(oled);
    ssd1306_display_text(oled, 0, "Status", 6, false);

    const InternalStates* states = agent->get_internal_states();
    if (!states) return;

    const char* labels[] = {"Hunger", "Happy", "Health", "Energy", "Social", "Curios", "Level", "Age"};
    float values[] = {states->hunger, states->happiness, states->health, states->energy, states->social, states->curiosity};

    // Start at page 2 to add a small top padding (pages: 2,3,4)
    for (int i = scroll_offset; i < scroll_offset + max_visible_items && i < total_items; ++i) {
        int page = 2 + (i - scroll_offset); // pages 2,3,4
        if (page > 5) break; // safety: don't draw beyond center area

        if (i < 6) {
            display_state_value(oled, page, labels[i], values[i]);
        } else {
            char buffer[32];
            if (i == 6) {
                snprintf(buffer, sizeof(buffer), "Level: %lu", states->level);
            } else if (i == 7) {
                int age_years = states->age / (3600 * 24 * 365);
                snprintf(buffer, sizeof(buffer), "Age: %d", age_years);
            }
            ssd1306_display_text_small(oled, page, 0, buffer, strlen(buffer), false, false);
        }
    }
}


void handle_screen_status_input(char button) {
    if (button == 'A') { // Scroll Up
        if (scroll_offset > 0) {
            scroll_offset--;
        }
    } else if (button == 'B') { // Scroll Down
        if (scroll_offset < total_items - max_visible_items) {
            scroll_offset++;
        }
    }
}

void screen_status_init() {
    // Reset scroll to top when entering the screen
    scroll_offset = 0;
}