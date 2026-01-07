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

// Track message changes for typewriter
static const char* last_msg = nullptr;

void draw_screen_main(SSD1306_t* oled) {
    clear_screen_center(oled);

    // Use central wrapper for characters
    draw_character_on_main_screen(oled);

    // Compute the message based on emotion and states
    const char* msg = nullptr;
    if (agent) {
        const InternalStates* states = agent->get_internal_states();
        const Emotion* em = agent->get_emotional_state();
        const char* ename = em ? em->name.c_str() : "neutral";
        
        // Priority 1: Critical needs (most urgent)
        if (states->dirty) {
            msg = dict_get("need_clean"); // "Please clean"
        } else if (states->hunger > 0.8f) {
            msg = dict_get("need_feed"); // "Feed me"
        } else if (states->health < 0.3f) {
            msg = dict_get("need_heal"); // "I'm sick"
        } else if (states->energy < 0.2f) {
            msg = dict_get("need_rest"); // "I'm tired"
        } else if (states->happiness < 0.3f || states->social < 0.3f) {
            msg = dict_get("need_socialize"); // "Play with me!"
        } 
        // Priority 2: Emotion-based messages (dynamic)
        else if (em && em->intensity > 0.2f) {
            msg = dict_emotion_message(ename);
        } 
        // Priority 3: Wellbeing-based fallback
        else {
            // Calculate wellbeing for status message
            float wellbeing = 0.0f;
            wellbeing += states->happiness * 0.25f;
            wellbeing += states->health * 0.25f;
            wellbeing += states->energy * 0.20f;
            wellbeing += (1.0f - states->hunger) * 0.15f;
            wellbeing += states->social * 0.10f;
            wellbeing += states->curiosity * 0.05f;
            
            msg = dict_status_from_wellbeing(wellbeing);
        }
    }

    // Start typewriter if there's a new message (appearance)
    // Only update if message changed to avoid flickering
    if (msg != last_msg) {
        last_msg = msg;
        if (msg) {
            int text_length = strlen(msg);
            int box_width = 16; // Максимальная ширина в символах для экрана 128px / 8px per char = 16
            ssd1306_display_text_box1(oled, 6, 0, msg, box_width, text_length, false, 50); // Задержка 50мс между шагами скроллинга
        }
    }
}