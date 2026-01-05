#include "screen_main.h"
#include "../../characters/pico/render_pico.h"
#include "../core/kharebeney_agent.h"
#include "ssd1306.h"
#include "../display.h"
#include "../lib/utlis.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "../lib/typewriter_manager.h"
#include "../lib/dictionary_text.h"

extern KharebeneyAgent* agent;

void draw_screen_main(SSD1306_t* oled) {
    clear_screen_center(oled);

    // Use central wrapper for characters
    draw_character_on_main_screen(oled);

    // Compute the message based on emotion (dictionary)
    const char* msg = NULL;
    if (agent) {
        const Emotion* em = agent->get_emotional_state();
        const char* ename = em ? em->name.c_str() : nullptr;
        
        // Check internal states for priority messages
        const InternalStates* states = agent->get_internal_states();
        if (states) {
            // Check for specific needs based on internal states
            if (states->dirty) {
                msg = dict_get("need_clean"); // "Please clean"
            } else if (states->hunger > 0.7f) {
                msg = dict_get("need_feed"); // "Feed me"
            } else if (states->health < 0.3f) {
                msg = dict_get("need_heal"); // "I'm sick"
            } else if (states->social < 0.3f) {
                msg = dict_get("need_socialize");
            } else if (states->energy < 0.2f) {
                msg = dict_get("need_rest");
            } else if (states->happiness < 0.3f) {
                msg = dict_get("need_socialize"); // Play is a form of social
            } else {
                // Fallback to emotion-based message
                msg = dict_emotion_message(ename);
            }
        } else {
            // Fallback to emotion-based message
            msg = dict_emotion_message(ename);
        }
    }

    // Start typewriter if there's a new message (appearance)
    if (msg) {
      // ssd1306_display_text_small(oled, 5, 0, msg, 0, false, false);
      int text_length = strlen(msg);
      int box_width = 16; // Максимальная ширина в символах для экрана 128px / 8px per char = 16
      ssd1306_display_text_box1(oled, 6, 0, msg, box_width, text_length, false, 50); // Задержка 50мс между шагами скроллинга
    }
}