#ifndef EMOTIONS_MRX_H
#define EMOTIONS_MRX_H

#include <stdint.h>
#include <cstring>

// =================================================================
// Shared emoji dimensions (keep all emoji sizes identical for stability)
// =================================================================
#define EMOJI_MRX_WIDTH 12
#define EMOJI_MRX_HEIGHT 12

// For backward compatibility with existing code that used specific names
#define EMOJI_NEUTRAL_WIDTH EMOJI_MRX_WIDTH
#define EMOJI_NEUTRAL_HEIGHT EMOJI_MRX_HEIGHT

// =================================================================
// Neutral Emotion (base template)
// =================================================================
const uint8_t emoji_neutral[EMOJI_MRX_HEIGHT][EMOJI_MRX_WIDTH] = {
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 1},
    {1, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0},
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
};

// =================================================================
// Happy / Joy (smiling mouth)
// =================================================================
const uint8_t emoji_happy[EMOJI_MRX_HEIGHT][EMOJI_MRX_WIDTH] = {
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1},
    {1, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 1},
    {1, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 1},
    {1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {0, 1, 0, 0, 0, 1, 1, 0, 0, 0, 1, 0},
    {0, 0, 1, 1, 1, 0, 0, 1, 1, 1, 0, 0},
};

// =================================================================
// Sad / Discontent (downturned mouth)
// =================================================================
const uint8_t emoji_sad[EMOJI_MRX_HEIGHT][EMOJI_MRX_WIDTH] = {
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 1},
    {1, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 1},
    {1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1},
    {1, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0},
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
};

// =================================================================
// Angry (furrowed brow)
// =================================================================
const uint8_t emoji_angry[EMOJI_MRX_HEIGHT][EMOJI_MRX_WIDTH] = {
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0},
    {1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1},
    {1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1},
    {1, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 1},
    {1, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 1},
    {1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1},
    {1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0},
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
};

// =================================================================
// Surprised / Excitement (open mouth)
// =================================================================
const uint8_t emoji_surprised[EMOJI_MRX_HEIGHT][EMOJI_MRX_WIDTH] = {
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1},
    {1, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 1},
    {1, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 1},
    {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 1, 1, 0, 1, 0, 0, 0, 1},
    {1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1},
    {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1},
    {0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0},
    {0, 0, 1, 1, 1, 1, 0, 1, 1, 1, 0, 0},
};

// =================================================================
// Additional emotion sprites (newly added to match EmotionSystem)
// These are intentionally small variations of existing sprites to
// preserve stability while providing dedicated bitmaps.
// =================================================================

// Apathy / indifferent (half-closed eyes, flat mouth)
const uint8_t emoji_apathy[EMOJI_MRX_HEIGHT][EMOJI_MRX_WIDTH] = {
    {0,0,1,1,1,1,1,1,1,1,0,0},
    {0,1,0,0,0,0,0,0,0,0,1,0},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,0,0,0,0,1,0,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,1,0,0,1,0,0,0,1},
    {1,0,0,1,0,0,0,0,1,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {0,1,0,0,0,0,0,0,0,0,1,0},
    {0,0,1,1,1,1,1,1,1,1,0,0},
};

// Capricious / playful (one eyebrow up, small smirk)
const uint8_t emoji_capricious[EMOJI_MRX_HEIGHT][EMOJI_MRX_WIDTH] = {
    {0,0,1,1,1,1,1,1,1,1,0,0},
    {0,1,1,0,0,0,0,0,0,1,1,0},
    {1,1,0,0,0,0,0,0,0,0,1,1},
    {1,0,0,0,0,1,0,0,0,0,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,1,1,1,1,0,0,0,1},
    {1,0,0,1,0,0,0,0,1,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {0,1,0,0,0,1,1,0,0,0,1,0},
    {0,0,1,1,1,0,0,1,1,1,0,0},
};

// Satisfaction (gentle smile; distinct array but close to happy)
const uint8_t emoji_satisfaction[EMOJI_MRX_HEIGHT][EMOJI_MRX_WIDTH] = {
    {0,0,1,1,1,1,1,1,1,1,0,0},
    {0,1,0,0,0,0,0,0,0,0,1,0},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,0,0,0,0,1,0,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,1,1,1,1,0,0,0,1},
    {1,0,0,1,0,1,1,0,1,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {0,1,0,0,0,1,1,0,0,0,1,0},
    {0,0,1,1,1,0,0,1,1,1,0,0},
};

// Love (heart eyes)
const uint8_t emoji_love[EMOJI_MRX_HEIGHT][EMOJI_MRX_WIDTH] = {
    {0,0,1,1,1,1,1,1,1,1,0,0},
    {0,1,0,1,0,0,0,0,1,0,1,0},
    {1,0,1,1,1,0,0,1,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,0,0,0,1,1,0,0,0,0,1},
    {1,0,0,0,1,1,1,1,0,0,0,1},
    {1,0,0,1,0,0,0,0,1,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {0,1,0,0,0,0,0,0,0,0,1,0},
    {0,0,1,1,1,1,1,1,1,1,0,0},
};

// Calm (very neutral; small relaxation cues)
const uint8_t emoji_calm[EMOJI_MRX_HEIGHT][EMOJI_MRX_WIDTH] = {
    {0,0,1,1,1,1,1,1,1,1,0,0},
    {0,1,0,0,0,0,0,0,0,0,1,0},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,1,1,1,1,1,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {0,1,0,0,0,0,0,0,0,0,1,0},
    {0,0,1,1,1,1,1,1,1,1,0,0},
};

// Lonely (variant of sad with a small tear)
const uint8_t emoji_lonely[EMOJI_MRX_HEIGHT][EMOJI_MRX_WIDTH] = {
    {0,0,1,1,1,1,1,1,1,1,0,0},
    {0,1,0,0,0,0,0,0,0,0,1,0},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,0,1,0,0,0,0,1,0,0,1},
    {1,0,0,0,1,1,1,1,0,0,0,1},
    {1,0,0,0,0,0,1,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,1,0,1},
    {0,1,0,0,0,0,0,0,0,0,1,0},
    {0,0,1,1,1,1,1,1,1,1,0,0},
};

// Fear (wide eyes with a small open mouth)
const uint8_t emoji_fear[EMOJI_MRX_HEIGHT][EMOJI_MRX_WIDTH] = {
    {0,0,1,1,1,1,1,1,1,1,0,0},
    {0,1,0,0,0,0,0,0,0,0,1,0},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,0,0,0,0,1,0,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,1,1,0,1,1,0,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,1,0,0,1,0,0,0,1},
    {1,0,0,1,0,0,1,0,1,0,0,1},
    {1,0,0,0,0,1,0,0,0,0,0,1},
    {0,1,0,0,0,0,1,0,0,0,1,0},
    {0,0,1,1,1,1,0,1,1,1,0,0},
};

// Curious (one eyebrow slightly raised)
const uint8_t emoji_curious[EMOJI_MRX_HEIGHT][EMOJI_MRX_WIDTH] = {
    {0,0,1,1,1,1,1,1,1,1,0,0},
    {0,1,0,0,0,0,0,0,0,0,1,0},
    {1,0,1,0,0,0,0,0,0,1,0,1},
    {1,0,0,1,0,0,0,0,1,0,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,1,1,0,0,0,0,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,1,1,1,1,0,0,0,1},
    {1,0,0,1,0,0,0,0,1,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {0,1,0,0,0,1,1,0,0,0,1,0},
    {0,0,1,1,1,0,0,1,1,1,0,0},
};

// =================================================================
// Helper: return pointer to the bitmap that matches the emotion name
// Keep all mappings here so that all emotion-to-sprite mapping is centralized.
// =================================================================
static inline const uint8_t* get_emotion_bitmap(const char* name) {
    if (!name) return (const uint8_t*)emoji_neutral;

    // Neutral state (base state - happy and calm)
    if (strcmp(name, "neutral") == 0)
        return (const uint8_t*)emoji_neutral;

    // Positive / happy emotions
    if (strcmp(name, "joy") == 0 || strcmp(name, "happy") == 0 || strcmp(name, "satisfaction") == 0)
        return (const uint8_t*)emoji_happy;
    // Also accept 'satisfied' explicitly
    if (strcmp(name, "satisfied") == 0)
        return (const uint8_t*)emoji_satisfaction;

    // Love
    if (strcmp(name, "love") == 0 || strcmp(name, "in_love") == 0)
        return (const uint8_t*)emoji_love;

    // Angry / hostile emotions
    if (strcmp(name, "anger") == 0 || strcmp(name, "angry") == 0)
        return (const uint8_t*)emoji_angry;

    // Sad / lonely emotions
    if (strcmp(name, "discontent") == 0 || strcmp(name, "sad") == 0 || strcmp(name, "loneliness") == 0)
        return (const uint8_t*)emoji_sad;

    // Lonely (explicit alias)
    if (strcmp(name, "lonely") == 0)
        return (const uint8_t*)emoji_lonely;

    // Apathy / indifferent
    if (strcmp(name, "apathy") == 0 || strcmp(name, "apathetic") == 0)
        return (const uint8_t*)emoji_apathy;

    // Capricious / playful
    if (strcmp(name, "capricious") == 0 || strcmp(name, "caprice") == 0)
        return (const uint8_t*)emoji_capricious;

    // Surprised / curiosity / fear / excitement -> use surprised sprite as fallback
    // Keep the original behavior but prefer dedicated sprites when present
    if (strcmp(name, "excitement") == 0)
        return (const uint8_t*)emoji_surprised;
    if (strcmp(name, "surprised") == 0)
        return (const uint8_t*)emoji_surprised;
    if (strcmp(name, "curiosity") == 0 || strcmp(name, "curious") == 0)
        return (const uint8_t*)emoji_curious;
    if (strcmp(name, "fear") == 0)
        return (const uint8_t*)emoji_fear;

    // Calm / sleepy -> neutral for now (sleepy sprite not implemented yet)
    if (strcmp(name, "calm") == 0 || strcmp(name, "sleepy") == 0)
        return (const uint8_t*)emoji_neutral;

    // Critical states (negative emotions)
    if (strcmp(name, "tired") == 0)
        return (const uint8_t*)emoji_sad; // Reuse sad for tired
    if (strcmp(name, "hunger_stress") == 0)
        return (const uint8_t*)emoji_sad; // Reuse sad for hungry
    if (strcmp(name, "sick") == 0)
        return (const uint8_t*)emoji_fear; // Reuse fear for sick

    // Confused -> map to surprised as a temporary fallback until a dedicated sprite exists
    if (strcmp(name, "confused") == 0)
        return (const uint8_t*)emoji_surprised;

    // Emoji name aliases (for compatibility)
    if (strcmp(name, "emoji_neutral") == 0)
        return (const uint8_t*)emoji_neutral;
    if (strcmp(name, "emoji_happy") == 0)
        return (const uint8_t*)emoji_happy;
    if (strcmp(name, "emoji_sad") == 0)
        return (const uint8_t*)emoji_sad;
    if (strcmp(name, "emoji_angry") == 0)
        return (const uint8_t*)emoji_angry;
    if (strcmp(name, "emoji_surprised") == 0)
        return (const uint8_t*)emoji_surprised;

    // default fallback
    return (const uint8_t*)emoji_neutral;
}

#endif // EMOTIONS_MRX_H