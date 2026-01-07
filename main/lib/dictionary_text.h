#ifndef DICTIONARY_TEXT_H
#define DICTIONARY_TEXT_H

// Simple dictionary of system texts (centralized strings for UI)
// Keep contents small and static to avoid dynamic allocations on embedded device

const char* dict_get(const char* key);

// Convenience helpers
const char* dict_emotion_message(const char* emotion_name); // returns nullptr if no message for neutral
const char* dict_get_food_name(const char* food_key);
const char* dict_status_from_wellbeing(float wellbeing); // returns status message based on overall wellbeing

#endif // DICTIONARY_TEXT_H
