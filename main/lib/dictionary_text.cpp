#include "dictionary_text.h"
#include <string.h>

// Static dictionary: add keys used by UI/screens here
struct KV { const char* key; const char* val; };

static const KV s_dict[] = {
    // Basic needs
    { "need_feed", "Feed me" },
    { "need_clean", "Please clean" },
    { "need_heal", "I'm sick" },
    { "need_socialize", "Play with me!" },
    { "need_rest", "I'm tired" },
    { "need_walk", "Let's explore!" },
    
    // Food names
    { "food_tea", "Tea" },
    { "food_kasha", "Kasha" },
    { "food_soup", "Soup" },
    { "food_candies", "Candies" },
    
    // Action responses
    { "action_healed", "Healed" },
    { "action_not_needed", "Not needed" },
    { "action_cleaned", "Cleaned" },
    { "action_nothing_to_clean", "Nothing to clean" },
    { "action_ate", "I ate" },
    { "action_refused", "I don't want" },
    { "action_punished", "Punished" },
    { "action_praised", "Praised" },
    
    // Emotional states - positive
    { "emotion_happy", "I'm happy!" },
    { "emotion_joy", "Yay! So happy!" },
    { "emotion_excited", "This is exciting!" },
    { "emotion_curious", "What's this?" },
    { "emotion_satisfied", "All is good" },
    { "emotion_love", "I love you!" },
    
    // Emotional states - neutral
    { "emotion_neutral", "Doing fine" },
    { "emotion_calm", "So peaceful..." },
    
    // Emotional states - negative
    { "emotion_sad", "I'm sad..." },
    { "emotion_lonely", "Play with me..." },
    { "emotion_tired", "So tired..." },
    { "emotion_hungry", "So hungry..." },
    { "emotion_sick", "I don't feel well" },
    { "emotion_scared", "I'm scared..." },
    { "emotion_angry", "Grrr!" },
    { "emotion_disappointed", "Boring..." },
    { "emotion_bored", "So boring..." },
    
    // Status messages
    { "status_happy", "Feeling great!" },
    { "status_good", "All good" },
    { "status_okay", "I'm okay" },
    { "status_bad", "Not feeling well" },
    { "status_sick", "Need medicine" },
    { "status_dirty", "Need cleaning" },
    
    // General
    { "emotion_need_help", "I need help!" },
    { "emotion_thinking", "Hmm..." },
    { "emotion_walking", "Walking..." }
};

const char* dict_get(const char* key) {
    if (!key) return nullptr;
    for (size_t i = 0; i < sizeof(s_dict)/sizeof(s_dict[0]); ++i) {
        if (strcmp(s_dict[i].key, key) == 0) return s_dict[i].val;
    }
    return nullptr;
}

const char* dict_emotion_message(const char* emotion_name) {
    if (!emotion_name) return dict_get("status_okay");
    
    // Positive emotions
    if (strcmp(emotion_name, "joy") == 0) return dict_get("emotion_joy");
    if (strcmp(emotion_name, "happiness") == 0) return dict_get("emotion_happy");
    if (strcmp(emotion_name, "excitement") == 0) return dict_get("emotion_excited");
    if (strcmp(emotion_name, "curiosity") == 0) return dict_get("emotion_curious");
    if (strcmp(emotion_name, "satisfaction") == 0) return dict_get("emotion_satisfied");
    if (strcmp(emotion_name, "love") == 0) return dict_get("emotion_love");
    
    // Neutral emotions
    if (strcmp(emotion_name, "neutral") == 0) return dict_get("emotion_neutral");
    if (strcmp(emotion_name, "calm") == 0) return dict_get("emotion_calm");
    if (strcmp(emotion_name, "apathy") == 0) return dict_get("emotion_bored");
    
    // Negative emotions
    if (strcmp(emotion_name, "loneliness") == 0) return dict_get("emotion_lonely");
    if (strcmp(emotion_name, "sad") == 0) return dict_get("emotion_sad");
    if (strcmp(emotion_name, "tired") == 0) return dict_get("emotion_tired");
    if (strcmp(emotion_name, "hunger_stress") == 0) return dict_get("emotion_hungry");
    if (strcmp(emotion_name, "sick") == 0) return dict_get("emotion_sick");
    if (strcmp(emotion_name, "fear") == 0) return dict_get("emotion_scared");
    if (strcmp(emotion_name, "anger") == 0) return dict_get("emotion_angry");
    if (strcmp(emotion_name, "discontent") == 0) return dict_get("emotion_disappointed");
    
    // Emoji names (for compatibility)
    if (strcmp(emotion_name, "emoji_hungry") == 0) return dict_get("need_feed");
    if (strcmp(emotion_name, "emoji_dirty") == 0) return dict_get("need_clean");
    if (strcmp(emotion_name, "emoji_sick") == 0) return dict_get("need_heal");
    if (strcmp(emotion_name, "emoji_neutral") == 0) return dict_get("emotion_neutral");
    
    // Default for unknown emotions
    return dict_get("emotion_need_help");
}

// Get status message based on overall wellbeing
const char* dict_status_from_wellbeing(float wellbeing) {
    if (wellbeing >= 0.8f) return dict_get("status_happy");
    if (wellbeing >= 0.6f) return dict_get("status_good");
    if (wellbeing >= 0.4f) return dict_get("status_okay");
    if (wellbeing >= 0.2f) return dict_get("status_bad");
    return dict_get("status_sick");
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
