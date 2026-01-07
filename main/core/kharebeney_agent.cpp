#include "kharebeney_agent.h"
#include "specialized_pools.h"
#include <esp_timer.h>
#include <cstring>
#include <cmath>
#include "simple_logger.h"

// Глобальная переменная агента
KharebeneyAgent* agent = nullptr;
const char* KharebeneyAgent::TAG = "KharebeneyAgent";

KharebeneyAgent::KharebeneyAgent() :
    step_count(0),
    current_action(nullptr),
    last_update_time(esp_timer_get_time() / 100),
    save_interval(SAVE_INTERVAL)
{
    // Инициализируем систему логирования
    simple_logger_init(LOG_LEVEL_INFO);
    
    // Инициализируем пулы памяти
    MemorySystemPool::init();
    EmotionSystemPool::init();
    KnowledgeBasePool::init();
    SearchCachePool::init();

    // Инициализируем кэш поиска
    global_search_cache.init();
    
    LOG_INFO("KharebeneyAgent initialized");
}

const char* KharebeneyAgent::update() {
    step_count++;
    uint32_t current_time = esp_timer_get_time() / 1000;

    LOG_DEBUG("Agent update started, step=%u", step_count);

    // Обновляем жизненный цикл
    lifecycle_system.update();

    // Обновляем внутренние состояния
    internal_state.update();

    // Обновляем эмоции с учётом текущих состояний
    const InternalStates* states = internal_state.get_states();
    emotion_system.update_with_states(states);

    // Обновляем память
    memory_system.update();

    // Принимаем решение
    const char* action = decide_enhanced();
    current_action = action;
    LOG_DEBUG("Agent decided action: %s", action);

    // Выполняем действие
    act_enhanced(action);
    LOG_DEBUG("Agent performed action: %s", action);

    // Управление памятью
    if (step_count % 10 == 0) {
        // Принудительная сборка мусора (в ESP32 это не нужно, но для совместимости)
        LOG_DEBUG("Memory management cycle, step=%u", step_count);
    }

    last_update_time = current_time;
    LOG_DEBUG("Agent update completed, step=%u", step_count);

    return action;
}

const char* KharebeneyAgent::decide_enhanced() {
    const InternalStates* states = internal_state.get_states();
    const Emotion* emotional_state = emotion_system.get_current_emotion();
    std::vector<std::string> learning_recommendations = learning_system.get_recommendations();

    // Получаем параметры активных промтов с учетом приоритетов типов
    PromptParams prompt_params = prompt_system.get_active_prompt_params();

    // Получаем веса действий
    const float* action_weights = decision_engine.get_action_weights();

    // Модифицируем веса действий на основе параметров промтов
    float modified_weights[7];
    for (int i = 0; i < 7; i++) {
        modified_weights[i] = action_weights[i] * prompt_params.action_priority[i];
    }

    // Дополнительно модифицируем веса на основе режимов из промтов
    if (prompt_params.learning_mode) {
        // В режиме обучения увеличиваем приоритет действий, способствующих обучению
        modified_weights[1] *= 1.3f; // play
        modified_weights[5] *= 1.3f; // explore
    }
    
    if (prompt_params.social_mode) {
        // В социальном режиме увеличиваем приоритет социальных действий
        modified_weights[4] *= 1.5f; // socialize
    }
    
    if (prompt_params.exploratory_mode) {
        // В исследовательском режиме увеличиваем приоритет исследования
        modified_weights[5] *= 1.4f; // explore
    }

    // Также можно модифицировать состояния на основе параметров промтов
    InternalStates modified_states = *states;
    modified_states.hunger += prompt_params.hunger_change;
    modified_states.happiness += prompt_params.happiness_change;
    modified_states.health += prompt_params.health_change;
    modified_states.energy += prompt_params.energy_change;
    modified_states.social += prompt_params.social_change;
    modified_states.curiosity += prompt_params.curiosity_change;
    
    // Ограничиваем значения состояний в допустимом диапазоне
    modified_states.hunger = std::max(0.0f, std::min(1.0f, modified_states.hunger));
    modified_states.happiness = std::max(0.0f, std::min(1.0f, modified_states.happiness));
    modified_states.health = std::max(0.0f, std::min(1.0f, modified_states.health));
    modified_states.energy = std::max(0.0f, std::min(1.0f, modified_states.energy));
    modified_states.social = std::max(0.0f, std::min(1.0f, modified_states.social));
    modified_states.curiosity = std::max(0.0f, std::min(1.0f, modified_states.curiosity));

    // Принимаем решение с учетом модифицированных весов и состояний
    // Интегрируем EmotionSystem в DecisionEngine для учета интенсивности и веса эмоций
    return decision_engine.decide((const float*)&modified_states, nullptr, modified_weights,
                                 emotional_state ? emotional_state->name.c_str() : "neutral");
}

void KharebeneyAgent::act_enhanced(const char* action) {
    const InternalStates* pre_state = internal_state.get_states();

    // Создаем эмбеддинг для предыдущего состояния
    Embedding pre_embedding = EmbeddingConverter::states_to_embedding((const float*)pre_state);

    // Выполняем действие
    bool action_success = internal_state.perform_action(action);

    const InternalStates* post_state = internal_state.get_states();

    // Создаем эмбеддинг для последующего состояния
    Embedding post_embedding = EmbeddingConverter::states_to_embedding((const float*)post_state);

    // Рассчитываем важность для памяти
    float importance = calculate_memory_importance(action, pre_state, post_state);

    // Записываем в память
    const LifecycleInfo lifecycle_info = lifecycle_system.get_current_stage_info();
    const Emotion* emotion = emotion_system.get_current_emotion();

    memory_system.store_memory(action, (const float*)pre_state, importance,
                               emotion ? emotion->name.c_str() : "neutral", &lifecycle_info);

    // Создаем комбинированный эмбеддинг для хранения в памяти
    std::string emotion_str = emotion ? emotion->name.c_str() : "neutral";
    Embedding combined_embedding = EmbeddingConverter::combined_embedding((const float*)pre_state, emotion_str, action);

    // Записываем эмбеддинги в систему памяти для семантического поиска
    memory_system.store_embedding(action, pre_embedding, post_embedding, combined_embedding, importance);

    // Записываем в базу знаний
    knowledge_base.record_action(action, (const float*)pre_state, (const float*)post_state);

    // Обучаемся на опыте с анализом изменений состояний
    learning_system.learn_from_experience(action, action_success, (const float*)pre_state, (const float*)post_state);

    // Обновляем Q-таблицу на основе награды (успеха)
    float reward = action_success ? importance : -importance * 0.5f; // Штраф за неудачу
    const char* actions[] = {"feed", "play", "heal", "rest", "socialize", "explore", "wait"};
    int action_idx = -1;
    for (int i = 0; i < 7; i++) {
        if (strcmp(action, actions[i]) == 0) {
            action_idx = i;
            break;
        }
    }
    if (action_idx >= 0) {
        decision_engine.update_q_table(action_idx, reward, (const float*)pre_state, (const float*)post_state);
    }

    // Записываем действие в менеджер баланса
    balance_manager.record_action(action, action_success);
}

float KharebeneyAgent::calculate_memory_importance(const char* action, const InternalStates* pre_state,
                                                  const InternalStates* post_state) const {
    float importance = 0.5f;

    // Увеличиваем важность для значимых действий
    if (strcmp(action, "play") == 0 || strcmp(action, "learn") == 0 || strcmp(action, "socialize") == 0) {
        importance += 0.2f;
    }

    // Учитываем изменения состояний
    float changes[] = {
        fabsf(post_state->hunger - pre_state->hunger),
        fabsf(post_state->happiness - pre_state->happiness),
        fabsf(post_state->health - pre_state->health),
        fabsf(post_state->energy - pre_state->energy),
        fabsf(post_state->social - pre_state->social),
        fabsf(post_state->curiosity - pre_state->curiosity)
    };

    for (float change : changes) {
        if (change > 0.1f) {
            importance += 0.1f;
        }
    }

    return std::min(importance, 1.0f);
}

void KharebeneyAgent::set_prompt(const char* prompt_type, const char* content, bool temporary, uint32_t duration, PromptType type) {
    prompt_system.set_prompt(prompt_type, content, temporary, duration, type);
    LOG_INFO("Prompt set: type=%s, content=%s", prompt_type, content);
}

void KharebeneyAgent::handle_user_input(const char* command) {
    prompt_system.handle_user_input(command);
    LOG_INFO("User input handled: command=%s", command);
}

bool KharebeneyAgent::offer_food(const char* food) {
    if (!food) return false;
    const InternalStates* s = internal_state.get_states();

    // Refuse if not hungry
    if (s->hunger < 0.2f) {
        LOG_INFO("Offer food '%s' refused: not hungry (hunger=%.2f)", food, s->hunger);
        return false;
    }

    // Accept - perform feed action
    internal_state.perform_action("feed");

    // Food specific effects
    std::string f(food);
    InternalStates ns = *internal_state.get_states();
    
    if (f == "tea") {
        ns.happiness = std::min(1.0f, ns.happiness + 0.03f);
        ns.energy = std::min(1.0f, ns.energy + 0.05f); // Tea gives small energy
    } else if (f == "kasha" || f == "soup") {
        ns.hunger = std::max(0.0f, ns.hunger - 0.1f); // extra fill
        ns.happiness = std::min(1.0f, ns.happiness + 0.05f);
        ns.energy = std::min(1.0f, ns.energy + 0.15f); // Substantial energy from warm food
    } else if (f == "candies" || f == "candy" || f == "конфеты") {
        ns.happiness = std::min(1.0f, ns.happiness + 0.15f);
        ns.health = std::max(0.0f, ns.health - 0.05f); // sweets harm health a bit
        ns.dirty = 1; // sweets may cause 'poop'
        ns.energy = std::min(1.0f, ns.energy + 0.10f); // Short energy boost
    }
    
    internal_state.set_states(&ns);
    
    LOG_INFO("Food accepted: %s (energy increased)", food);
    return true;
}

bool KharebeneyAgent::needs_treatment() const {
    const InternalStates* s = internal_state.get_states();
    return s->health < 0.9f; // simple threshold
}

void KharebeneyAgent::apply_medicine() {
    // Apply heal action a few times to restore health
    for (int i = 0; i < 3; ++i) {
        internal_state.perform_action("heal");
    }
    LOG_INFO("Medicine applied");
}

bool KharebeneyAgent::has_poop() const {
    return internal_state.is_dirty();
}

void KharebeneyAgent::clean_poop() {
    internal_state.set_dirty(false);
    // small happiness increase after cleaning
    InternalStates ns = *internal_state.get_states();
    ns.happiness = std::min(1.0f, ns.happiness + 0.05f);
    internal_state.set_states(&ns);
    LOG_INFO("Toilet cleaned");
}

void KharebeneyAgent::punish() {
    // Reduce happiness and maybe improve discipline (simplified)
    InternalStates ns = *internal_state.get_states();
    ns.happiness = std::max(0.0f, ns.happiness - 0.15f);
    ns.social = std::max(0.0f, ns.social - 0.05f);
    internal_state.set_states(&ns);
    LOG_INFO("Pet punished");
}

void KharebeneyAgent::praise() {
    InternalStates ns = *internal_state.get_states();
    ns.happiness = std::min(1.0f, ns.happiness + 0.15f);
    ns.social = std::min(1.0f, ns.social + 0.05f);
    internal_state.set_states(&ns);
    LOG_INFO("Pet praised");
}

void KharebeneyAgent::trigger_emotion(const char* emotion, float intensity) {
    emotion_system.trigger_emotion(emotion, intensity);
    LOG_INFO("Emotion triggered: emotion=%s, intensity=%.2f", emotion, intensity);
}

const char* KharebeneyAgent::get_emotional_description() const {
    return emotion_system.get_emotional_description();
}

std::vector<std::string> KharebeneyAgent::get_learning_insights() const {
    LearningInsights insights = learning_system.get_insights();
    std::vector<std::string> result;

    result.insert(result.end(), insights.best_actions.begin(), insights.best_actions.end());
    result.insert(result.end(), insights.worst_actions.begin(), insights.worst_actions.end());

    return result;
}

const LifecycleInfo KharebeneyAgent::get_lifecycle_info() const {
    return lifecycle_system.get_current_stage_info();
}

std::vector<MemoryRecord> KharebeneyAgent::search_memories(const char* query) const {
    return memory_system.search_memories(query);
}

std::vector<MemoryRecord> KharebeneyAgent::search_memories_by_embedding(const Embedding& query_embedding, float threshold) const {
    return memory_system.search_memories_by_embedding(query_embedding, threshold);
}

void KharebeneyAgent::get_memory_summary(uint32_t* total, uint32_t* retrievals, uint32_t* consolidations) const {
    memory_system.get_memory_summary(total, retrievals, consolidations);
}

void KharebeneyAgent::optimize_behavior() {
    LOG_DEBUG("Starting behavior optimization");
    
    learning_system.optimize_learning();
    prompt_system.optimize_prompts();
    balance_manager.update(); // Адаптируем баланс

    LOG_INFO("Behavior optimized");
}

KharebeneyErrorCode KharebeneyAgent::save_state(const char* filename) {
    // Для ESP32 сохраняем в файл или флеш память
    // Упрощенная версия - сохраняем в бинарный файл
    const char* actual_filename = filename ? filename : "/spiffs/agent_state.bin";

    FILE* file = fopen(actual_filename, "wb");
    if (!file) {
        printf("Failed to open file for saving: %s\n", actual_filename);
        return KHAREBENEY_ERROR_FILE_IO;
    }

    // Сохраняем каждую систему
    // Используем динамическое выделение для избежания переполнения стека
    uint8_t* buffer = (uint8_t*)malloc(8192); // Увеличиваем размер буфера для безопасности
    if (!buffer) {
        fclose(file);
        printf("Failed to allocate memory for saving state\n");
        return KHAREBENEY_ERROR_MEMORY_ALLOCATION;
    }

    size_t total_size = 0;

    // InternalState
    size_t size = internal_state.serialize(buffer + total_size, 8192 - total_size);
    if (size == 0) {
        printf("Error: InternalState serialization failed\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_SERIALIZATION_FAILED;
    }
    total_size += size;

    // EmotionSystem
    size = emotion_system.serialize(buffer + total_size, 8192 - total_size);
    if (size == 0) {
        printf("Error: EmotionSystem serialization failed\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_SERIALIZATION_FAILED;
    }
    total_size += size;

    // LearningSystem
    size = learning_system.serialize(buffer + total_size, 8192 - total_size);
    if (size == 0) {
        printf("Error: LearningSystem serialization failed\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_SERIALIZATION_FAILED;
    }
    total_size += size;

    // BalanceManager
    size = balance_manager.serialize(buffer + total_size, 8192 - total_size);
    if (size == 0) {
        printf("Error: BalanceManager serialization failed\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_SERIALIZATION_FAILED;
    }
    total_size += size;

    // MemorySystem
    size = memory_system.serialize(buffer + total_size, 8192 - total_size);
    if (size == 0) {
        printf("Error: MemorySystem serialization failed\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_SERIALIZATION_FAILED;
    }
    total_size += size;

    // Записываем метаданные
    uint32_t metadata[2] = {step_count, last_update_time};
    if (fwrite(metadata, sizeof(metadata), 1, file) != 1) goto save_error;
    if (fwrite(&total_size, sizeof(total_size), 1, file) != 1) goto save_error;
    if (fwrite(buffer, 1, total_size, file) != total_size) {
        free(buffer);
        goto save_error;
    }

    free(buffer);
    fclose(file);
    LOG_INFO("State saved to %s", actual_filename);
    return KHAREBENEY_SUCCESS;

save_error:
    free(buffer);
    fclose(file);
    LOG_ERROR("Failed to save state");
    return KHAREBENEY_ERROR_FILE_IO;
}

KharebeneyErrorCode KharebeneyAgent::load_state(const char* filename) {
    const char* actual_filename = filename ? filename : "/spiffs/agent_state.bin";

    FILE* file = fopen(actual_filename, "rb");
    if (!file) {
        printf("State file not found: %s\n", actual_filename);
        return KHAREBENEY_ERROR_FILE_IO;
    }

    // Читаем метаданные
    uint32_t metadata[2];
    size_t total_size;

    if (fread(metadata, sizeof(metadata), 1, file) != 1) {
        fclose(file);
        return KHAREBENEY_ERROR_FILE_IO;
    }
    if (fread(&total_size, sizeof(total_size), 1, file) != 1) {
        fclose(file);
        return KHAREBENEY_ERROR_FILE_IO;
    }

    step_count = metadata[0];
    last_update_time = metadata[1];

    // Читаем данные
    uint8_t* buffer = (uint8_t*)malloc(total_size);
    if (!buffer) {
        fclose(file);
        return KHAREBENEY_ERROR_MEMORY_ALLOCATION;
    }

    if (fread(buffer, 1, total_size, file) != total_size) {
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_FILE_IO;
    }

    // Десериализуем системы
    size_t offset = 0;

    size_t size = internal_state.deserialize(buffer + offset, total_size - offset);
    if (size == 0) {
        printf("Error: InternalState deserialization failed\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_DESERIALIZATION_FAILED;
    }
    offset += size;
    
    // Проверяем валидность состояния после десериализации
    if (!internal_state.validate_state()) {
        printf("Error: InternalState validation failed after deserialization\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_INVALID_STATE;
    }

    size = emotion_system.deserialize(buffer + offset, total_size - offset);
    if (size == 0) {
        printf("Error: EmotionSystem deserialization failed\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_DESERIALIZATION_FAILED;
    }
    offset += size;
    
    // Проверяем валидность состояния после десериализации
    if (!emotion_system.validate_state()) {
        printf("Error: EmotionSystem validation failed after deserialization\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_INVALID_STATE;
    }

    size = learning_system.deserialize(buffer + offset, total_size - offset);
    if (size == 0) {
        printf("Error: LearningSystem deserialization failed\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_DESERIALIZATION_FAILED;
    }
    offset += size;
    
    // Проверяем валидность состояния после десериализации
    if (!learning_system.validate_state()) {
        printf("Error: LearningSystem validation failed after deserialization\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_INVALID_STATE;
    }

    size = balance_manager.deserialize(buffer + offset, total_size - offset);
    if (size == 0) {
        printf("Error: BalanceManager deserialization failed\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_DESERIALIZATION_FAILED;
    }
    offset += size;
    
    // Проверяем валидность состояния после десериализации
    if (!balance_manager.validate_state()) {
        printf("Error: BalanceManager validation failed after deserialization\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_INVALID_STATE;
    }

    // MemorySystem
    size = memory_system.deserialize(buffer + offset, total_size - offset);
    if (size == 0) {
        printf("Error: MemorySystem deserialization failed\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_DESERIALIZATION_FAILED;
    }
    offset += size;
    
    // Проверяем валидность состояния после десериализации
    if (!memory_system.validate_state()) {
        printf("Error: MemorySystem validation failed after deserialization\n");
        free(buffer);
        fclose(file);
        return KHAREBENEY_ERROR_INVALID_STATE;
    }

    free(buffer);
    fclose(file);
    LOG_INFO("State loaded from %s", actual_filename);
    return KHAREBENEY_SUCCESS;
}

KharebeneyErrorCode KharebeneyAgent::reset_knowledge_base() {
    // Сброс всех систем к начальному состоянию
    internal_state = InternalState();
    balance_manager = BalanceManager();
    knowledge_base = KnowledgeBase();
    emotion_system = EmotionSystem();
    learning_system = LearningSystem();
    lifecycle_system = LifecycleSystem();
    memory_system = MemorySystem();
    prompt_system = PromptSystems();

    // Сброс внутренних переменных
    step_count = 0;
    current_action = nullptr;
    last_update_time = esp_timer_get_time() / 1000;

    LOG_WARN("Knowledge base reset complete");
    return KHAREBENEY_SUCCESS;
}