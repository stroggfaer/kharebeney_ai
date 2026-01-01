#include "render_pico.h"
#include "../../core/kharebeney_agent.h"
#include "emotions_mrx.h"
#include "../../lib/utlis.h"
#include <cstring>

extern KharebeneyAgent* agent;

void render_pico(SSD1306_t* oled) {
    if (!agent) {
        // Если агент не инициализирован, рисуем нейтральное лицо
        display_centered_sprite(oled, (const uint8_t*)emoji_neutral, EMOJI_NEUTRAL_WIDTH, EMOJI_NEUTRAL_HEIGHT, 4);
        return;
    }

    // const Emotion* emotion = agent->get_emotional_state(); // Пока не используется
    const uint8_t* sprite_to_render = (const uint8_t*)emoji_neutral;
    uint8_t width = EMOJI_NEUTRAL_WIDTH;
    uint8_t height = EMOJI_NEUTRAL_HEIGHT;

    // Логика выбора эмоций пока отключена для теста
    // if (emotion && emotion->name.c_str()) {
    //     if (strcmp(emotion->name.c_str(), "joy") == 0) {
    //         // sprite_to_render = (const uint8_t*)emoji_happy;
    //         // width = EMOJI_HAPPY_WIDTH;
    //         // height = EMOJI_HAPPY_HEIGHT;
    //     } else if (strcmp(emotion->name.c_str(), "sadness") == 0) {
    //         // sprite_to_render = (const uint8_t*)emoji_sad;
    //         // width = EMOJI_SAD_WIDTH;
    //         // height = EMOJI_SAD_HEIGHT;
    //     }
    // }
    
    display_centered_sprite(oled, sprite_to_render, width, height, 2); // pixel_size = 2
}