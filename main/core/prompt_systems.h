#ifndef PROMPT_SYSTEMS_H
#define PROMPT_SYSTEMS_H

#include <stdint.h>
#include <vector>
#include <string>
#include <unordered_map>
#include "simple_systems.h"  // Для других структур из simple_systems
#include "../config.h"

// Структура параметров промта
typedef struct {
    float hunger_change;      // Изменение голода (-1.0 до 1.0)
    float happiness_change;   // Изменение счастья (-1.0 до 1.0)
    float health_change;      // Изменение здоровья (-1.0 до 1.0)
    float energy_change;      // Изменение энергии (-1.0 до 1.0)
    float social_change;      // Изменение социальности (-1.0 до 1.0)
    float curiosity_change;   // Изменение любопытства (-1.0 до 1.0)
    float action_priority[7]; // Приоритеты действий (0.0 до 2.0)
    bool learning_mode;       // Режим обучения
    bool social_mode;         // Социальный режим
    bool exploratory_mode;    // Исследовательский режим
} PromptParams;

// Структура временного промта
typedef struct {
    std::string content;
    uint32_t expires;
    PromptParams parameters; // Параметры промта
} TemporaryPrompt;

class PromptSystems {
private:
    std::unordered_map<std::string, std::string> prompts;
    std::unordered_map<std::string, TemporaryPrompt> temporary_prompts;
    uint32_t max_prompts;
    
    // Параметры по умолчанию для различных типов промтов
    PromptParams default_params;
    
    static const char* TAG;

public:
    PromptSystems();
    ~PromptSystems() = default;

    // Основные методы управления промтами
    void set_prompt(const char* prompt_type, const char* content, bool temporary = false, uint32_t duration = 3600);
    void unset_prompt(const char* prompt_type);
    std::string get_prompt(const char* prompt_type) const;
    bool has_prompt(const char* prompt_type) const;
    
    // Методы работы с параметрами промтов
    PromptParams parse_prompt_parameters(const char* content) const;
    void apply_prompt_parameters(const PromptParams& params);
    PromptParams get_active_prompt_params() const;
    
    // Методы для работы с временными промтами
    void cleanup_expired_prompts();
    bool is_prompt_expired(const char* prompt_type) const;
    
    // Системные методы
    std::string generate_combined_prompt(const float* states, const char* emotional_state,
                                       const std::vector<std::string>* learning_recommendations = nullptr) const;
    void optimize_prompts();
    
    // Геттеры
    size_t get_total_prompts() const;
    const std::unordered_map<std::string, std::string>& get_prompts() const { return prompts; }
    const std::unordered_map<std::string, TemporaryPrompt>& get_temporary_prompts() const { return temporary_prompts; }
};

#endif // PROMPT_SYSTEMS_H