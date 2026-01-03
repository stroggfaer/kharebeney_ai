#include "render_pico.h"
#include "../../core/kharebeney_agent.h"
#include "emotions_mrx.h"
#include "../../lib/utlis.h"
#include <cstring>

extern KharebeneyAgent* agent;

// Простая анимация: Pico будет двигаться влево/вправо внутри границ экрана
static bool pico_initialized = false;
static int pico_x = 0;
static int pico_y = 0;
static int pico_prev_x = -1;
static int pico_prev_y = -1;
static int pico_dir = 1; // 1 = вправо, -1 = влево
static int pico_tick = 0;
static const int PICO_PIXEL_SIZE = 2;
static int pico_total_w = 0;
static int pico_total_h = 0;
static int pico_left_bound = 2;
static int pico_right_bound = 126; // will be recalculated in init

void pico_init() {
    pico_total_w = EMOJI_NEUTRAL_WIDTH * PICO_PIXEL_SIZE;
    pico_total_h = EMOJI_NEUTRAL_HEIGHT * PICO_PIXEL_SIZE;
    pico_x = (128 - pico_total_w) / 2; // центр
    pico_y = (64 - pico_total_h) / 2;
    pico_prev_x = pico_x;
    pico_prev_y = pico_y;
    pico_dir = 1;
    pico_tick = 0;
    pico_left_bound = 2; // небольшой отступ
    pico_right_bound = 128 - pico_total_w - 2;
    if (pico_right_bound < pico_left_bound) pico_right_bound = pico_left_bound;
    pico_initialized = true;
}

void pico_reset() {
    pico_initialized = false;
    pico_prev_x = -1;
    pico_prev_y = -1;
}

void pico_clear(SSD1306_t* oled) {
    if (!oled) return;
    if (!pico_initialized) {
        // Если не инициализирован, всё равно очищаем центр (на случай, если sprite был в центре)
        int cx = (128 - EMOJI_NEUTRAL_WIDTH * PICO_PIXEL_SIZE) / 2;
        int cy = (64 - EMOJI_NEUTRAL_HEIGHT * PICO_PIXEL_SIZE) / 2;
        clear_sprite_region(oled, cx, cy, PICO_PIXEL_SIZE, EMOJI_NEUTRAL_WIDTH, EMOJI_NEUTRAL_HEIGHT);
        return;
    }
    // Очищаем как предыдущую позицию, так и текущую (на всякий случай)
    if (pico_prev_x >= 0)
        clear_sprite_region(oled, pico_prev_x, pico_prev_y, PICO_PIXEL_SIZE, EMOJI_NEUTRAL_WIDTH, EMOJI_NEUTRAL_HEIGHT);
    clear_sprite_region(oled, pico_x, pico_y, PICO_PIXEL_SIZE, EMOJI_NEUTRAL_WIDTH, EMOJI_NEUTRAL_HEIGHT);
}

void render_pico(SSD1306_t* oled) {
    // Если агент отсутствует используем старое поведение: центрированный спрайт
    if (!agent) {
        display_centered_sprite(oled, (const uint8_t*)emoji_neutral, EMOJI_NEUTRAL_WIDTH, EMOJI_NEUTRAL_HEIGHT, 4);
        return;
    }

    if (!pico_initialized) pico_init();
    // Лог — только ключевой вызов для персонажа
    printf("RENDER_PICO: called agent=%p x=%d dir=%d\n", (void*)agent, pico_x, pico_dir);

    // Сохраняем предыдущую позицию и очищаем её аккуратно
    pico_prev_x = pico_x;
    pico_prev_y = pico_y;

    // Простая тиковая логика: двигаемся на 1 пиксель каждый тик (для заметности)
    pico_tick++;
    // Двигаемся на 1 пиксель каждый вызов
    pico_x += pico_dir * 1; // шаг 1px
    if (pico_x <= pico_left_bound) {
        pico_x = pico_left_bound;
        pico_dir = 1;
    } else if (pico_x >= pico_right_bound) {
        pico_x = pico_right_bound;
        pico_dir = -1;
    }

    if (pico_prev_x != pico_x) {
        // Легкий отладочный вывод — только изменения позиции
        printf("PICO: tick=%d prev=%d cur=%d dir=%d\n", pico_tick, pico_prev_x, pico_x, pico_dir);
        // Очищаем область предыдущей позиции
        clear_sprite_region(oled, pico_prev_x, pico_prev_y, PICO_PIXEL_SIZE, EMOJI_NEUTRAL_WIDTH, EMOJI_NEUTRAL_HEIGHT);
    }

    // Отрисовка спрайта в текущей позиции
    display_sprite(oled, (const uint8_t*)emoji_neutral, EMOJI_NEUTRAL_WIDTH, EMOJI_NEUTRAL_HEIGHT, PICO_PIXEL_SIZE, pico_x, pico_y);
}