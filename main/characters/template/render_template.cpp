#include "render_template.h"
#include "frames_template.h"
#include "../../lib/utlis.h"
#include <stdio.h>

// Simple example implementation following the pattern
static bool initialized = false;
static int curr_x = 0;
static int curr_y = 0;
static int prev_x = -1;
static int prev_y = -1;
static int dir = 1;
static const int PIX = 2;

void template_init() {
    curr_x = (128 - TEMPLATE_FRAME_W * PIX) / 2;
    curr_y = (64 - TEMPLATE_FRAME_H * PIX) / 2;
    prev_x = curr_x;
    prev_y = curr_y;
    dir = 1;
    initialized = true;
}

void template_reset() {
    initialized = false;
    prev_x = -1;
    prev_y = -1;
}

void template_clear(SSD1306_t* oled) {
    if (!oled) return;
    if (prev_x >= 0) {
        clear_sprite_region(oled, prev_x, prev_y, PIX, TEMPLATE_FRAME_W, TEMPLATE_FRAME_H);
    }
}

void render_template(SSD1306_t* oled) {
    if (!initialized) template_init();

    // Simple left-right loop
    prev_x = curr_x;
    curr_x += dir * 1;
    if (curr_x <= 2) { curr_x = 2; dir = 1; }
    if (curr_x >= 128 - TEMPLATE_FRAME_W * PIX - 2) { curr_x = 128 - TEMPLATE_FRAME_W * PIX - 2; dir = -1; }

    if (prev_x != curr_x) {
        printf("ANIM_TEMPLATE: prev=%d cur=%d dir=%d\n", prev_x, curr_x, dir);
        clear_sprite_region(oled, prev_x, prev_y, PIX, TEMPLATE_FRAME_W, TEMPLATE_FRAME_H);
    }

    // Alternate frames (very simple) using a tiny time base
    static int fcnt = 0; fcnt = (fcnt + 1) % 8;
    const uint8_t* frame = (fcnt < 4) ? (const uint8_t*)template_frame_0 : (const uint8_t*)template_frame_1;

    display_sprite(oled, frame, TEMPLATE_FRAME_W, TEMPLATE_FRAME_H, PIX, curr_x, curr_y);
}
