#ifndef KHAREBNEY_AGENT_H
#define KHAREBNEY_AGENT_H

#include "internal_state.h"
#include "balance_manager.h"
#include "emotion_system.h"
#include "learning_system.h"
#include "simple_systems.h"
#include "prompt_systems.h"  // Добавляем систему промтов
#include "embedding.h"  // Добавляем систему эмбеддингов
#include "../config.h"
#include "error_handling.h"
#include "simple_logger.h"

class KharebeneyAgent {
private:
    InternalState internal_state;
    BalanceManager balance_manager;
    KnowledgeBase knowledge_base;
    DecisionEngine decision_engine;
    EmotionSystem emotion_system;
    LearningSystem learning_system;
    LifecycleSystem lifecycle_system;
    MemorySystem memory_system;
    PromptSystems prompt_system;

    uint32_t step_count;
    const char* current_action;
    uint32_t last_update_time;
    uint32_t save_interval;
    uint32_t last_feed_time_ms;

    static const char* TAG;

    const char* decide_enhanced();
    void act_enhanced(const char* action);
    float calculate_memory_importance(const char* action, const InternalStates* pre_state,
                                    const InternalStates* post_state) const;

public:
    KharebeneyAgent();
    ~KharebeneyAgent() = default;

    const char* update();
    void set_prompt(const char* prompt_type, const char* content, bool temporary = false, uint32_t duration = 3600, PromptType type = PROMPT_BEHAVIORAL);
    void handle_user_input(const char* command);
    void trigger_emotion(const char* emotion, float intensity);
    const char* get_emotional_description() const;

    // Simple interaction helpers used by UI screens
    bool offer_food(const char* food); // returns true if pet accepted the food
    bool needs_treatment() const;
    void apply_medicine();
    bool has_poop() const;
    void clean_poop();
    void punish();
    void praise();
    std::vector<std::string> get_learning_insights() const;
    const LifecycleInfo get_lifecycle_info() const;
    std::vector<MemoryRecord> search_memories(const char* query) const;
    std::vector<MemoryRecord> search_memories_by_embedding(const Embedding& query_embedding, float threshold = 0.7f) const;
    void get_memory_summary(uint32_t* total, uint32_t* retrievals, uint32_t* consolidations) const;
    void optimize_behavior();

    // Сохранение/загрузка
    KharebeneyErrorCode save_state(const char* filename = nullptr);
    KharebeneyErrorCode load_state(const char* filename = nullptr);
    KharebeneyErrorCode reset_knowledge_base(); // Сброс базы знаний

    // Геттеры для отладки
    uint32_t get_step_count() const { return step_count; }
    const char* get_current_action() const { return current_action; }
    const InternalStates* get_internal_states() const { return internal_state.get_states(); }
    const Emotion* get_emotional_state() const { return emotion_system.get_current_emotion(); }
    const EmotionSystem& get_emotion_system() const { return emotion_system; }
    const LearningSystem& get_learning_system() const { return learning_system; }
    const PromptSystems& get_prompt_system() const { return prompt_system; }
    PromptSystems& get_prompt_system() { return prompt_system; }
    
    // Логирование текущего состояния персонажа
    void log_character_states() const { internal_state.log_current_states(); }
};

// Объявление глобальной переменной агента
extern KharebeneyAgent* agent;

#endif // KHAREBNEY_AGENT_H