#include "dictionary_text.h"
#include <string.h>

// Static dictionary: add keys used by UI/screens here
struct KV { const char* key; const char* val; };

static const KV s_dict[] = {
    { "emotion_need_help", "I need help!" },
    { "need_feed", "Feed me" },
    { "need_clean", "Please clean" },
    { "need_heal", "I'm sick" },
    { "need_socialize", "Play with me!" },
    { "need_rest", "I'm tired" },

    { "food_tea", "Tea" },
    { "food_kasha", "Kasha" },
    { "food_soup", "Soup" },
    { "food_candies", "Candies" },

    { "action_healed", "Healed" },
    { "action_not_needed", "Not needed" },
    { "action_cleaned", "Cleaned" },
    { "action_nothing_to_clean", "Nothing to clean" },
    { "action_ate", "I ate" },
    { "action_refused", "I don't want" },
    { "action_punished", "Punished" },
    { "action_praised", "Praised" }
};

const char* dict_get(const char* key) {
    if (!key) return nullptr;
    for (size_t i = 0; i < sizeof(s_dict)/sizeof(s_dict[0]); ++i) {
        if (strcmp(s_dict[i].key, key) == 0) return s_dict[i].val;
    }
    return nullptr;
}

const char* dict_emotion_message(const char* emotion_name) {
    if (!emotion_name) return nullptr;
    // Very small mapping — expand as needed
    if (strcmp(emotion_name, "emoji_hungry") == 0) return dict_get("need_feed");
    if (strcmp(emotion_name, "emoji_dirty") == 0) return dict_get("need_clean");
    if (strcmp(emotion_name, "emoji_sick") == 0) return dict_get("need_heal");
    // neutral and unknown emotions return a generic hint
    if (strcmp(emotion_name, "emoji_neutral") == 0) return nullptr;
    return dict_get("emotion_need_help");
}

const char* dict_get_food_name(const char* food_key) {
    if (!food_key) return nullptr;
    // keys like "tea", "kasha" etc.
    if (strcmp(food_key, "tea") == 0) return dict_get("food_tea");
    if (strcmp(food_key, "kasha") == 0) return dict_get("food_kasha");
    if (strcmp(food_key, "soup") == 0) return dict_get("food_soup");
    if (strcmp(food_key, "candies") == 0) return dict_get("food_candies");
    return nullptr;
}
