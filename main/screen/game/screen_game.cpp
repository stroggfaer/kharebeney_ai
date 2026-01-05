#include "screen_game.h"
#include "../core/kharebeney_agent.h"
#include "ssd1306.h"
#include "../display.h"
#include "../lib/utlis.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern KharebeneyAgent* agent;

void draw_screen_game(SSD1306_t* oled) {
    // Массив текстов для очереди
    const char* messages[] = {
        "Hello World! This is a typewriter effect demo.",
        "1Hello World! demo.",
        "2Hello World! demo."
    };
    int num_messages = sizeof(messages) / sizeof(messages[0]);

    // Вызов очереди с интервалом 2 секунды между текстами и скоростью печатания 200 мс
    typewriter_effect_queue(oled, messages, num_messages, 3, 2000, 200, nullptr);
}