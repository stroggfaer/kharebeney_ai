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
    last_update_time(esp_timer_get_time() / 1000),  // Исправлено деление на 100 -> 1000
    save_interval(SAVE_INTERVAL),
    last_feed_time_ms(0)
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
    
    // Выведем текущее состояние сразу после инициализации
    internal_state.log_current_states();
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

    // ДОБАВЛЕННЫЙ ЛОГ: логируем состояние перед действием
    LOG_DEBUG("BEFORE ACTION: hunger=%.3f, energy=%.3f, health=%.3f, happiness=%.3f",
              states->hunger, states->energy, states->health, states->happiness);

    // Выполняем действие
    act_enhanced(action);
    LOG_DEBUG("Agent performed action: %s", action);

    // ДОБАВЛЕННЫЙ ЛОГ: логируем состояние после действия
    const InternalStates* post_states = internal_state.get_states();
    LOG_DEBUG("AFTER ACTION: hunger=%.3f, energy=%.3f, health=%.3f, happiness=%.3f",
              post_states->hunger, post_states->energy, post_states->health, post_states->happiness);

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

    // ДОБАВЛЕННЫЙ ЛОГ: логируем веса действий
    LOG_DEBUG("DECISION: hunger=%.3f, energy=%.3f, health=%.3f, happiness=%.3f, social=%.3f, curiosity=%.3f",
              states->hunger, states->energy, states->health, states->happiness, states->social, states->curiosity);
    LOG_DEBUG("DECISION: emotion=%s (intensity=%.2f)",
              emotional_state ? emotional_state->name.c_str() : "neutral",
              emotional_state ? emotional_state->intensity : 0.0f);
    LOG_DEBUG("DECISION: weights: feed=%.2f, play=%.2f, heal=%.2f, rest=%.2f, socialize=%.2f, explore=%.2f, wait=%.2f",
              modified_weights[0], modified_weights[1], modified_weights[2], modified_weights[3],
              modified_weights[4], modified_weights[5], modified_weights[6]);

    // Промты влияют ТОЛЬКО на приоритеты действий и режимы, но не изменяют
    // напрямую текущие значения состояний (чтобы не было резких скачков).

    // Принимаем решение с учетом модифицированных весов и текущих состояний
    // Интегрируем EmotionSystem в DecisionEngine для учета интенсивности и веса эмоций
    const char* action = decision_engine.decide((const float*)states, nullptr, modified_weights,
                                               emotional_state ? emotional_state->name.c_str() : "neutral");

    LOG_DEBUG("DECISION: selected action=%s", action);

    // Предотвращаем автоматическое выполнение feed - только вручную пользователем
    if (strcmp(action, "feed") == 0) {
        LOG_DEBUG("Feed action replaced with rest - manual only");
        action = "rest";
    }

    return action;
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
    uint32_t now = esp_timer_get_time() / 1000;

    if (now - last_feed_time_ms < 8000) {  // 8 сек кулдаун
        LOG_INFO("Feed on cooldown: %u ms left", 8000 - (now - last_feed_time_ms));
        return false;
    }
    const InternalStates* s = internal_state.get_states();

    // Refuse if already full (hunger >= 95% = 0.95)
    // Hunger: 1.0 = сыт, 0.0 = голодный
   if (s->hunger >= 0.95f) {
        LOG_INFO("Offer food '%s' refused: already full (hunger=%.2f)", food, s->hunger);
        return false;
    }

    // Store initial values for comparison
    float initial_hunger = s->hunger;
    float initial_energy = s->energy;

    // Accept - perform feed action (базовое кормление: +10% hunger, +10% energy)
    ESP_LOGD(TAG, "FOOD OFFER: Starting feed action for food='%s', initial hunger=%.3f", food, initial_hunger);
    internal_state.perform_action("feed");

    // Get the state after feed action
    InternalStates ns = *internal_state.get_states();
    
    // Store the values after feed action to track changes
    float after_feed_hunger = ns.hunger;
    float after_feed_energy = ns.energy;
    
    ESP_LOGD(TAG, "FOOD OFFER: After feed action, hunger=%.3f->%.3f (%+.3f), energy=%.3f->%.3f (%+.3f)",
             initial_hunger, after_feed_hunger, after_feed_hunger - initial_hunger,
             initial_energy, after_feed_energy, after_feed_energy - initial_energy);
    
    // Food specific effects (дополнительные эффекты от разных видов еды)
    // НЕ увеличиваем energy напрямую - это делается через perform_action("feed")
    // Только изменяем happiness, health и dirty для разных видов еды
    std::string f(food);
    
    if (f == "tea") {
        ns.happiness = std::min(1.0f, ns.happiness + 0.03f);
        // Energy уже увеличена через perform_action("feed")
    } else if (f == "kasha" || f == "soup") {
        // Теплая еда дает дополнительное насыщение, но теперь ограничиваем это изменение
        // для предотвращения аномального поведения системы
        float hunger_increase = 0.1f;  // 10% увеличение
        
        // Убедимся, что мы не увеличиваем hunger больше, чем положено
        // и контролируем, чтобы не было аномального увеличения
        ns.hunger = std::min(1.0f, ns.hunger + hunger_increase);
        
        // Также добавим дополнительную проверку: если начальный hunger был низким,
        // то ограничим максимальное значение, чтобы избежать резких скачков
        if (initial_hunger < 0.2f) {
            // Если питомец был голоден, ограничиваем максимальный hunger после еды
            ns.hunger = std::min(ns.hunger, std::min(0.5f, initial_hunger + 0.3f));
        }
        
        ns.happiness = std::min(1.0f, ns.happiness + 0.05f);
        // Energy уже увеличена через perform_action("feed")
    } else if (f == "candies" || f == "candy" || f == "конфеты") {
        ns.happiness = std::min(1.0f, ns.happiness + 0.15f);
        ns.health = std::max(0.0f, ns.health - 0.05f); // sweets harm health a bit
        ns.dirty = 1; // sweets may cause 'poop'
        // Energy уже увеличена через perform_action("feed")
    }
    
    // Additional validation to prevent anomalous increases
    if (ns.hunger < after_feed_hunger) {
        // This should never happen, but just in case
        ESP_LOGW(TAG, "WARNING: Final hunger (%.3f) is less than after-feed hunger (%.3f)",
                 ns.hunger, after_feed_hunger);
        ns.hunger = after_feed_hunger;
    }
    
    // Log the changes for debugging
    ESP_LOGD(TAG, "FOOD OFFER: food='%s', initial hunger=%.3f, after-feed hunger=%.3f, final hunger=%.3f",
             food, initial_hunger, after_feed_hunger, ns.hunger);
    
    internal_state.set_states(&ns);

    last_feed_time_ms = now;

    LOG_INFO("Food accepted: %s (hunger and energy increased)", food);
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