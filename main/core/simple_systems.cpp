#include "simple_systems.h"
#include "specialized_pools.h"
#include "simple_logger.h"
#include "emotion_system.h"  // Добавляем для доступа к Emotion
#include <esp_timer.h>
#include <algorithm>
#include <cstring>

// KnowledgeBase
KnowledgeBase::KnowledgeBase() : max_knowledge(MAX_KNOWLEDGE) {
    // Инициализируем пул памяти для KnowledgeBase
    KnowledgeBasePool::init();
}

void KnowledgeBase::record_action(const char* action, const float* pre_state, const float* post_state) {
    if (knowledge.size() >= max_knowledge) {
        // Удаляем старую запись
        knowledge.erase(knowledge.begin());
    }

    KnowledgeRecord record;
    record.action = KnowledgePooledString(action);
    record.timestamp = esp_timer_get_time() / 1000;

    // Копируем состояния (предполагаем 6 состояний: hunger, happiness, health, energy, social, curiosity)
    const char* state_names[] = {"hunger", "happiness", "health", "energy", "social", "curiosity"};
    for (int i = 0; i < 6; ++i) {
        record.pre_state[state_names[i]] = pre_state[i];
        record.post_state[state_names[i]] = post_state[i];
    }

    knowledge.push_back(record);
}

// DecisionEngine
DecisionEngine::DecisionEngine() : learning_rate(0.1f), discount_factor(0.9f), exploration_rate(0.3f) {
    action_weights[0] = 0.8f; // feed
    action_weights[1] = 0.7f; // play
    action_weights[2] = 0.9f; // heal
    action_weights[3] = 0.6f; // rest
    action_weights[4] = 0.5f; // socialize
    action_weights[5] = 0.4f; // explore
    action_weights[6] = 0.3f; // wait

    // Инициализация Q-таблицы
    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 6; j++) {
            q_table[i][j] = 0.5f; // Начальное значение
        }
    }
}

void DecisionEngine::update_q_table(int action_idx, float reward, const float* prev_states, const float* curr_states) {
    if (action_idx < 0 || action_idx >= 7) return;

    // ДОБАВЛЕННЫЙ ЛОГ: логируем начальные параметры обновления Q-таблицы
    const char* actions[] = {"feed", "play", "heal", "rest", "socialize", "explore", "wait"};
    LOG_DEBUG("Q-TABLE UPDATE: action=%s, reward=%.2f", actions[action_idx], reward);
    
    if (prev_states) {
        LOG_DEBUG("Q-TABLE UPDATE: prev_states: hunger=%.3f, happiness=%.3f, health=%.3f, energy=%.3f, social=%.3f, curiosity=%.3f",
                  prev_states[0], prev_states[1], prev_states[2], prev_states[3], prev_states[4], prev_states[5]);
    }
    if (curr_states) {
        LOG_DEBUG("Q-TABLE UPDATE: curr_states: hunger=%.3f, happiness=%.3f, health=%.3f, energy=%.3f, social=%.3f, curiosity=%.3f",
                  curr_states[0], curr_states[1], curr_states[2], curr_states[3], curr_states[4], curr_states[5]);
    }

    // Обновление Q-значения по формуле Q-learning
    float max_next_q = 0.0f;
    for (int a = 0; a < 7; a++) {
        float avg_state_value = 0.0f;
        for (int s = 0; s < 6; s++) {
            avg_state_value += q_table[a][s];
        }
        avg_state_value /= 6.0f;
        if (avg_state_value > max_next_q) {
            max_next_q = avg_state_value;
        }
    }

    // Формула обновления Q-значения
    float td_target = reward + discount_factor * max_next_q;
    float current_q = 0.0f;
    for (int s = 0; s < 6; s++) {
        current_q += q_table[action_idx][s];
    }
    current_q /= 6.0f;
    float td_error = td_target - current_q;

    // ДОБАВЛЕННЫЙ ЛОГ: логируем параметры Q-learning
    LOG_DEBUG("Q-TABLE UPDATE: td_target=%.3f, current_q=%.3f, td_error=%.3f", td_target, current_q, td_error);

    // Обновляем Q-значения для всех состояний
    for (int s = 0; s < 6; s++) {
        float old_q = q_table[action_idx][s];
        q_table[action_idx][s] += learning_rate * td_error;
        // Ограничиваем значения в диапазоне [0, 1]
        if (q_table[action_idx][s] < 0.0f) q_table[action_idx][s] = 0.0f;
        if (q_table[action_idx][s] > 1.0f) q_table[action_idx][s] = 1.0f;
        
        // ДОБАВЛЕННЫЙ ЛОГ: логируем изменения Q-значений
        if (fabsf(q_table[action_idx][s] - old_q) > 0.01f) {
            LOG_DEBUG("Q-TABLE UPDATE: Q[%s][%d] changed from %.3f to %.3f", actions[action_idx], s, old_q, q_table[action_idx][s]);
        }
    }

    // Обновляем веса действий на основе Q-таблицы
    float avg_q_value = 0.0f;
    for (int s = 0; s < 6; s++) {
        avg_q_value += q_table[action_idx][s];
    }
    avg_q_value /= 6.0f;
    
    // ДОБАВЛЕННОЕ ОГРАНИЧЕНИЕ: предотвращаем неконтролируемый рост весов действий
    const float MAX_WEIGHT = 2.0f;
    if (avg_q_value > MAX_WEIGHT) {
        avg_q_value = MAX_WEIGHT;
        LOG_DEBUG("Q-TABLE UPDATE: Weight[%s] limited to %.3f", actions[action_idx], MAX_WEIGHT);
    }
    
    // ДОБАВЛЕННЫЙ ЛОГ: логируем изменение веса действия
    float old_weight = action_weights[action_idx];
    action_weights[action_idx] = avg_q_value;
    LOG_DEBUG("Q-TABLE UPDATE: Weight[%s] changed from %.3f to %.3f", actions[action_idx], old_weight, action_weights[action_idx]);
}

int DecisionEngine::select_action(const float* states, bool* is_exploration) const {
    // Определяем индекс действия на основе эмоционального состояния и текущих состояний
    float rand_val = (float)rand() / RAND_MAX;
    if (is_exploration) *is_exploration = (rand_val < exploration_rate);

    if (rand_val < exploration_rate) {
        // Случайное действие (исследование)
        return rand() % 7;
    } else {
        // Наилучшее действие на основе Q-таблицы
        int best_action = 0;
        float best_value = -1.0f;  // Инициализируем отрицательным значением

        for (int a = 0; a < 7; a++) {
            float action_value = 0.0f;
            for (int s = 0; s < 6; s++) {
                action_value += q_table[a][s] * states[s];
            }

            if (action_value > best_value) {
                best_value = action_value;
                best_action = a;
            }
        }

        return best_action;
    }
}

const char* DecisionEngine::decide(const float* states, const float* sensor_data,
                                   const float* weights, const char* emotional_state) {
    // Массив названий действий
    const char* actions[] = {"feed", "play", "heal", "rest", "socialize", "explore", "wait"};
    
    // Определяем индекс действия на основе весов и состояний
    float rand_val = (float)rand() / RAND_MAX;
    bool is_exploration = (rand_val < exploration_rate * 0.5f); // Умеренное уменьшение вероятности случайных действий
    
    // ДОБАВЛЕННЫЙ ЛОГ: логируем начальные параметры решения
    LOG_DEBUG("DECISION ENGINE: emotional_state=%s, exploration_rate=%.2f, rand_val=%.2f, is_exploration=%d",
              emotional_state ? emotional_state : "none", exploration_rate, rand_val, is_exploration);
    
    if (is_exploration) {
        // Случайное действие (исследование)
        int random_action = rand() % 7;
        LOG_DEBUG("DECISION ENGINE: EXPLORATION - random action=%s", actions[random_action]);
        return actions[random_action];
    } else {
        // Наилучшее действие на основе весов и текущих состояний
        int best_action = 0;
        float best_value = -1.0f;
        
        // ДОБАВЛЕННЫЙ ЛОГ: логируем начальные веса
        LOG_DEBUG("DECISION ENGINE: Initial weights: feed=%.2f, play=%.2f, heal=%.2f, rest=%.2f, socialize=%.2f, explore=%.2f, wait=%.2f",
                  weights[0], weights[1], weights[2], weights[3], weights[4], weights[5], weights[6]);
        
        for (int a = 0; a < 7; a++) {
            // Базовая ценность действия - комбинация веса и влияния эмоций
            float action_value = weights[a];
            
            // ДОБАВЛЕННЫЙ ЛОГ: логируем начальное значение для каждого действия
            LOG_DEBUG("DECISION ENGINE: Action %s - base value=%.2f", actions[a], action_value);
            
            // Учитываем влияние эмоционального состояния
            if (emotional_state) {
                if (strcmp(emotional_state, "joy") == 0 || strcmp(emotional_state, "excitement") == 0) {
                    if (a == 1 || a == 5) {
                        action_value *= 1.2f; // play, explore
                        LOG_DEBUG("DECISION ENGINE: Action %s - increased by joy/excitement to %.2f", actions[a], action_value);
                    }
                } else if (strcmp(emotional_state, "anger") == 0) {
                    if (a == 2) {
                        action_value *= 1.2f; // heal
                        LOG_DEBUG("DECISION ENGINE: Action %s - increased by anger to %.2f", actions[a], action_value);
                    }
                } else if (strcmp(emotional_state, "fear") == 0) {
                    if (a == 2 || a == 3) {
                        action_value *= 1.2f; // heal, rest
                        LOG_DEBUG("DECISION ENGINE: Action %s - increased by fear to %.2f", actions[a], action_value);
                    }
                } else if (strcmp(emotional_state, "loneliness") == 0) {
                    if (a == 4) {
                        action_value *= 1.5f; // socialize
                        LOG_DEBUG("DECISION ENGINE: Action %s - increased by loneliness to %.2f", actions[a], action_value);
                    }
                }
            }
            
            // Учитываем текущие состояния
            if (states) {
                // Если голод низкий, увеличиваем приоритет кормления (но агент не выполняет автоматически)
                if (a == 0 && states[0] < 0.3f) {
                    action_value *= 1.5f; // feed if hungry
                    LOG_DEBUG("DECISION ENGINE: Action %s - increased by hunger (hunger=%.2f) to %.2f",
                              actions[a], states[0], action_value);
                }
                // Если здоровье низкое, увеличиваем приоритет исцеления
                if (a == 2 && states[2] < 0.3f) {
                    action_value *= 1.5f; // heal
                    LOG_DEBUG("DECISION ENGINE: Action %s - increased by low health (health=%.2f) to %.2f",
                              actions[a], states[2], action_value);
                }
                // Если энергия низкая, увеличиваем приоритет отдыха
                if (a == 3 && states[3] < 0.3f) {
                    action_value *= 1.4f; // rest
                    LOG_DEBUG("DECISION ENGINE: Action %s - increased by low energy (energy=%.2f) to %.2f",
                              actions[a], states[3], action_value);
                }
                // Если социальность низкая, увеличиваем приоритет общения
                if (a == 4 && states[4] < 0.3f) {
                    action_value *= 1.3f; // socialize
                    LOG_DEBUG("DECISION ENGINE: Action %s - increased by low social (social=%.2f) to %.2f",
                              actions[a], states[4], action_value);
                }
                // Если любопытство высокое, увеличиваем приоритет исследования
                if (a == 5 && states[5] > 0.7f) {
                    action_value *= 1.2f; // explore
                    LOG_DEBUG("DECISION ENGINE: Action %s - increased by high curiosity (curiosity=%.2f) to %.2f",
                              actions[a], states[5], action_value);
                }
            }
            
            // ВАЖНО: Учитываем, что веса действий могут быть уже модифицированы
            // промтами, поэтому увеличиваем их влияние, чтобы они не были
            // перекрыты другими факторами
            if (weights[a] > 1.0f) {
                // Если вес действия выше базового, увеличиваем его влияние
                action_value *= 1.1f; // Увеличиваем влияние модифицированных весов
                LOG_DEBUG("DECISION ENGINE: Action %s - increased by modified weight (weight=%.2f) to %.2f",
                          actions[a], weights[a], action_value);
            }
            
            // ДОБАВЛЕННОЕ ОГРАНИЧЕНИЕ: предотвращаем неконтролируемый рост весов
            const float MAX_ACTION_VALUE = 3.0f;
            if (action_value > MAX_ACTION_VALUE) {
                action_value = MAX_ACTION_VALUE;
                LOG_DEBUG("DECISION ENGINE: Action %s - value limited to %.2f", actions[a], MAX_ACTION_VALUE);
            }
            
            if (action_value > best_value) {
                best_value = action_value;
                best_action = a;
                LOG_DEBUG("DECISION ENGINE: Action %s - new best value=%.2f", actions[a], best_value);
            }
        }
        
        // ДОБАВЛЕННЫЙ ЛОГ: логируем финальное решение
        LOG_DEBUG("DECISION ENGINE: FINAL DECISION - action=%s, value=%.2f", actions[best_action], best_value);
        
        // Возвращаем строку действия по индексу
        return actions[best_action];
    }
}

// LifecycleSystem
LifecycleSystem::LifecycleSystem() : age(0), last_update(esp_timer_get_time() / 1000) {
    stage = "newborn";
}

void LifecycleSystem::update() {
    uint32_t current_time = esp_timer_get_time() / 1000;
    uint32_t time_delta = current_time - last_update;
    age += time_delta;  // age в миллисекундах

    // Простая логика стадий (пороги в секундах, age в ms → age/1000)
    // newborn: 0-10 сек, child: 10-30 сек, teenager: 30-60 сек, adult: 60-100 сек, elder: 100+ сек
    uint32_t age_sec = age / 1000;
    if (age_sec < 10) stage = "newborn";
    else if (age_sec < 30) stage = "child";
    else if (age_sec < 60) stage = "teenager";
    else if (age_sec < 100) stage = "adult";
    else stage = "elder";

    last_update = current_time;
}

const LifecycleInfo LifecycleSystem::get_current_stage_info() const {
    LifecycleInfo info;
    info.stage_name = stage;
    info.age = age / 1000;  // возраст в секундах (ИСПРАВЛЕНО: ms → sec)
    info.biological_age = (age / 1000) / 10.0f;  // биологический возраст в секундах / 10
    info.maturity_level = std::min(1.0f, (age / 1000) / 100.0f);  // полная зрелость за 100 секунд
    return info;
}

// MemorySystem
MemorySystem::MemorySystem() :
    max_memories(MAX_MEMORIES),
    retrievals(0),
    consolidations(0) {
    // Инициализируем пул памяти для MemorySystem
    MemorySystemPool::init();
}

void MemorySystem::update() {
    // Удаляем старые воспоминания
    if (memories.size() > max_memories) {
        memories.erase(memories.begin(), memories.end() - max_memories);
    }
}

void MemorySystem::store_memory(const char* action, const float* context, float importance,
                               const char* emotion, const LifecycleInfo* lifecycle_stage) {
    if (memories.size() >= max_memories) {
        // Удаляем наименее важные
        std::sort(memories.begin(), memories.end(),
            [](const MemoryRecord& a, const MemoryRecord& b) {
                return a.importance < b.importance;
            });
        memories.erase(memories.begin(), memories.end() - max_memories / 2);
    }

    MemoryRecord record;
    record.action = MemoryPooledString(action);
    record.importance = importance;
    record.emotion = MemoryPooledString(emotion ? emotion : "");
    record.lifecycle_stage = *lifecycle_stage;
    record.timestamp = esp_timer_get_time() / 1000;

    // Копируем контекст
    const char* context_names[] = {"hunger", "happiness", "health", "energy", "social", "curiosity"};
    for (int i = 0; i < 6; ++i) {
        record.context[context_names[i]] = context[i];
    }

    // Создаём комбинированный эмбеддинг для семантического поиска
    std::string emotion_str = emotion ? emotion : "neutral";
    record.embedding = EmbeddingConverter::combined_embedding(context, emotion_str, action);

    memories.push_back(record);
}

void MemorySystem::store_embedding(const char* action, const Embedding& pre_state_embedding,
                                   const Embedding& post_state_embedding, const Embedding& combined_embedding, float importance) {
    if (memories.size() >= max_memories) {
        // Удаляем наименее важные
        std::sort(memories.begin(), memories.end(),
            [](const MemoryRecord& a, const MemoryRecord& b) {
                return a.importance < b.importance;
            });
        memories.erase(memories.begin(), memories.end() - max_memories / 2);
    }

    MemoryRecord record;
    record.action = MemoryPooledString(action);
    record.importance = importance;
    record.emotion = MemoryPooledString("neutral");  // Временно устанавливаем нейтральную эмоцию
    record.lifecycle_stage = LifecycleInfo();  // Пустая структура
    record.timestamp = esp_timer_get_time() / 1000;
    record.embedding = combined_embedding; // Сохраняем комбинированный эмбеддинг

    // Копируем контекст из эмбеддинга (первые 6 компонентов)
    const char* context_names[] = {"hunger", "happiness", "health", "energy", "social", "curiosity"};
    float states[6];
    EmbeddingConverter::embedding_to_states(record.embedding, states);
    for (int i = 0; i < 6; ++i) {
        record.context[context_names[i]] = states[i];
    }

    memories.push_back(record);
}

std::vector<MemoryRecord> MemorySystem::search_memories_by_embedding(const Embedding& query_embedding, float threshold) const {
    // Увеличиваем счетчик обращений
    MemorySystem* non_const_this = const_cast<MemorySystem*>(this);
    non_const_this->retrievals++;

    // Создаем хэш запроса для кэширования
    uint32_t query_hash = 0;
    for (int i = 0; i < EMBEDDING_DIM; i++) {
        uint32_t float_bits = *reinterpret_cast<const uint32_t*>(&query_embedding.data[i]);
        query_hash = query_hash * 31 + float_bits;
    }

    // Проверяем кэш
    SearchCache* cache = get_safe_search_cache();
    if (cache) {
        SearchCacheEntry* cached_entry = cache->find(query_hash, threshold);
        if (cached_entry) {
            LOG_DEBUG("Cache hit for embedding search, hash=%u", query_hash);
            // Восстанавливаем результаты из кэша
            std::vector<MemoryRecord> cached_results;
            const MemoryRecord* records_ptr = static_cast<const MemoryRecord*>(cached_entry->results_data);

            for (uint32_t i = 0; i < cached_entry->result_count; i++) {
                cached_results.push_back(records_ptr[i]);
            }

            return cached_results;
        }
    }

    // Измеряем время выполнения
    int64_t start_time = esp_timer_get_time();
    std::vector<MemoryRecord> results;

    // Предварительно фильтруем воспоминания по порогу схожести
    std::vector<std::pair<MemoryRecord, float>> filtered_memories;
    for (const auto& memory : memories) {
        float similarity = memory.embedding.cosine_similarity(query_embedding);
        if (similarity >= threshold) {
            filtered_memories.push_back({memory, similarity});
        }
    }

    // Сортируем по схожести (только отфильтрованные)
    std::sort(filtered_memories.begin(), filtered_memories.end(),
        [](const std::pair<MemoryRecord, float>& a, const std::pair<MemoryRecord, float>& b) {
            return a.second > b.second;
        });

    // Преобразуем обратно в вектор MemoryRecord
    for (const auto& pair : filtered_memories) {
        results.push_back(pair.first);
    }

    int64_t end_time = esp_timer_get_time();
    LOG_DEBUG("Embedding search completed in %lld us, results: %zu", end_time - start_time, results.size());

    // Кэшируем результаты (упрощенная версия)
    if (!results.empty() && results.size() <= 10 && cache) { // Кэшируем только небольшие результаты
        // Сериализуем результаты для кэширования
        size_t data_size = results.size() * sizeof(MemoryRecord);
        
        // Проверяем, достаточно ли места в кэше
        size_t current_cache_usage = SearchCachePool::get_used_size();
        size_t available_space = SearchCachePool::get_total_size() - current_cache_usage;
        
        if (data_size <= available_space / 2) { // Ограничиваем размер данных до половины свободного места
            void* serialized_data = SEARCH_CACHE_ALLOC(data_size);
            if (serialized_data) {
                memcpy(serialized_data, results.data(), data_size);
                cache->store(query_hash, threshold, results.size(), serialized_data, data_size);
                LOG_DEBUG("Cached embedding search results, hash=%u", query_hash);
            }
        }
    }

    return results;
}

std::vector<MemoryRecord> MemorySystem::search_memories(const char* query) const {
    MemorySystem* non_const_this = const_cast<MemorySystem*>(this);
    non_const_this->retrievals++;
    std::vector<MemoryRecord> results;

    // Создаем хэш запроса для кэширования
    uint32_t query_hash = 0;
    if (query) {
        for (int i = 0; query[i] != '\0'; i++) {
            query_hash = query_hash * 31 + query[i];
        }
    }

    // Проверяем кэш
    SearchCache* cache = get_safe_search_cache();
    if (cache) {
        SearchCacheEntry* cached_entry = cache->find(query_hash, 0.0f); // Для текстового поиска threshold = 0.0f
        if (cached_entry) {
            LOG_DEBUG("Cache hit for text search, hash=%u", query_hash);
            // Восстанавливаем результаты из кэша
            std::vector<MemoryRecord> cached_results;
            const MemoryRecord* records_ptr = static_cast<const MemoryRecord*>(cached_entry->results_data);

            for (uint32_t i = 0; i < cached_entry->result_count; i++) {
                cached_results.push_back(records_ptr[i]);
            }

            return cached_results;
        }
    }

    for (const auto& memory : memories) {
        std::string mem_str = std::string(memory.action.c_str() ? memory.action.c_str() : "") + " " +
                             std::string(memory.emotion.c_str() ? memory.emotion.c_str() : "");
        if (mem_str.find(query) != std::string::npos) {
            results.push_back(memory);
        }
    }

    // Кэшируем результаты (упрощенная версия)
    if (!results.empty() && results.size() <= 10 && cache) { // Кэшируем только небольшие результаты
        // Сериализуем результаты для кэширования
        size_t data_size = results.size() * sizeof(MemoryRecord);
        
        // Проверяем, достаточно ли места в кэше
        size_t current_cache_usage = SearchCachePool::get_used_size();
        size_t available_space = SearchCachePool::get_total_size() - current_cache_usage;
        
        if (data_size <= available_space / 2) { // Ограничиваем размер данных до половины свободного места
            void* serialized_data = SEARCH_CACHE_ALLOC(data_size);
            if (serialized_data) {
                memcpy(serialized_data, results.data(), data_size);
                cache->store(query_hash, 0.0f, results.size(), serialized_data, data_size); // Для текстового поиска threshold = 0.0f
                LOG_DEBUG("Cached text search results, hash=%u", query_hash);
            }
        }
    }

    return results;
}

void MemorySystem::get_memory_summary(uint32_t* total, uint32_t* ret, uint32_t* cons) const {
    *total = memories.size();
    *ret = retrievals;
    *cons = consolidations;
}


// Добавляем методы сериализации и десериализации для MemorySystem
size_t MemorySystem::serialize(uint8_t* buffer, size_t buffer_size) const {
    if (!buffer) {
        printf("Error: MemorySystem serialize - null buffer\n");
        return 0;
    }
    
    if (buffer_size < sizeof(uint32_t) * 3) {
        printf("Error: MemorySystem serialize - insufficient buffer size for basic info\n");
        return 0;
    }

    size_t offset = 0;
    
    // Сохраняем базовую информацию
    *(uint32_t*)(buffer + offset) = max_memories;
    offset += sizeof(uint32_t);
    *(uint32_t*)(buffer + offset) = retrievals;
    offset += sizeof(uint32_t);
    *(uint32_t*)(buffer + offset) = consolidations;
    offset += sizeof(uint32_t);

    // Сохраняем количество воспоминаний
    uint32_t memory_count = memories.size();
    *(uint32_t*)(buffer + offset) = memory_count;
    offset += sizeof(uint32_t);

    // Сохраняем каждое воспоминание
    for (const auto& memory : memories) {
        // Проверяем, достаточно ли места в буфере
        size_t required_space = sizeof(uint32_t) + // длина строки action
                               (memory.action.c_str() ? strlen(memory.action.c_str()) : 0) + 1 + // строка action
                               sizeof(float) + // importance
                               sizeof(uint32_t) + // длина строки emotion
                               (memory.emotion.c_str() ? strlen(memory.emotion.c_str()) : 0) + 1 + // строка emotion
                               sizeof(uint32_t) + // timestamp
                               sizeof(LifecycleInfo) + // lifecycle_stage
                               EMBEDDING_DIM * sizeof(float) + // embedding data
                               sizeof(uint32_t); // количество элементов в context
         
        if (offset + required_space > buffer_size) {
            printf("Error: MemorySystem serialize - insufficient buffer size. Required: %zu, Available: %zu\n", offset + required_space, buffer_size);
            return 0; // Буфер слишком мал
        }

        // Сохраняем длину строки action
        *(uint32_t*)(buffer + offset) = memory.action.get_length();
        offset += sizeof(uint32_t);
                
        // Сохраняем строку action
        if (memory.action.c_str()) {
            strcpy((char*)(buffer + offset), memory.action.c_str());
            offset += memory.action.get_length() + 1;
        } else {
            *(char*)(buffer + offset) = '\0';
            offset += 1;
        }
                
        // Сохраняем importance
        *(float*)(buffer + offset) = memory.importance;
        offset += sizeof(float);
                
        // Сохраняем длину строки emotion
        *(uint32_t*)(buffer + offset) = memory.emotion.get_length();
        offset += sizeof(uint32_t);
                
        // Сохраняем строку emotion
        if (memory.emotion.c_str()) {
            strcpy((char*)(buffer + offset), memory.emotion.c_str());
            offset += memory.emotion.get_length() + 1;
        } else {
            *(char*)(buffer + offset) = '\0';
            offset += 1;
        }
        
        // Сохраняем timestamp
        *(uint32_t*)(buffer + offset) = memory.timestamp;
        offset += sizeof(uint32_t);
        
        // Сохраняем lifecycle_stage
        memcpy(buffer + offset, &memory.lifecycle_stage, sizeof(LifecycleInfo));
        offset += sizeof(LifecycleInfo);
        
        // Сохраняем embedding
        for (int i = 0; i < EMBEDDING_DIM; i++) {
            *(float*)(buffer + offset) = memory.embedding.data[i];
            offset += sizeof(float);
        }
        
        // Сохраняем количество элементов в context
        uint32_t context_size = memory.context.size();
        *(uint32_t*)(buffer + offset) = context_size;
        offset += sizeof(uint32_t);
        
        // Сохраняем элементы контекста
        for (const auto& ctx_pair : memory.context) {
            // Проверяем, достаточно ли места
            if (offset + sizeof(uint32_t) + ctx_pair.first.length() + 1 + sizeof(float) > buffer_size) {
                printf("Error: MemorySystem serialize - insufficient buffer size during context serialization\n");
                return 0;
            }
            
            // Сохраняем длину ключа
            *(uint32_t*)(buffer + offset) = ctx_pair.first.length();
            offset += sizeof(uint32_t);
            
            // Сохраняем ключ
            strcpy((char*)(buffer + offset), ctx_pair.first.c_str());
            offset += ctx_pair.first.length() + 1;
            
            // Сохраняем значение
            *(float*)(buffer + offset) = ctx_pair.second;
            offset += sizeof(float);
        }
    }

    return offset;
}

bool MemorySystem::deserialize(const uint8_t* buffer, size_t buffer_size) {
    if (!buffer) {
        printf("Error: MemorySystem deserialize - null buffer\n");
        return false;
    }
    
    if (buffer_size < sizeof(uint32_t) * 4) {
        printf("Error: MemorySystem deserialize - insufficient buffer size for basic info\n");
        return false;
    }

    size_t offset = 0;

    // Восстанавливаем базовую информацию
    max_memories = *(uint32_t*)(buffer + offset);
    offset += sizeof(uint32_t);
    retrievals = *(uint32_t*)(buffer + offset);
    offset += sizeof(uint32_t);
    consolidations = *(uint32_t*)(buffer + offset);
    offset += sizeof(uint32_t);

    // Проверяем, достаточно ли места для чтения количества воспоминаний
    if (offset + sizeof(uint32_t) > buffer_size) {
        printf("Error: MemorySystem deserialize - buffer underflow when reading memory count\n");
        return false;
    }
    
    // Восстанавливаем количество воспоминаний
    uint32_t memory_count = *(uint32_t*)(buffer + offset);
    offset += sizeof(uint32_t);

    // Очищаем текущие воспоминания
    memories.clear();

    // Восстанавливаем каждое воспоминание
    for (uint32_t i = 0; i < memory_count; i++) {
        if (offset + sizeof(uint32_t) > buffer_size) {
            printf("Error: MemorySystem deserialize - buffer underflow when reading action length\n");
            return false; // Недостаточно данных
        }

        // Восстанавливаем длину строки action
        uint32_t action_len = *(uint32_t*)(buffer + offset);
        offset += sizeof(uint32_t);
        
        if (offset + action_len + 1 > buffer_size) {
            printf("Error: MemorySystem deserialize - buffer underflow when reading action string\n");
            return false; // Недостаточно данных
        }
        
        // Восстанавливаем строку action
        std::string action((char*)(buffer + offset));
        offset += action_len + 1;
        
        if (offset + sizeof(float) > buffer_size) {
            printf("Error: MemorySystem deserialize - buffer underflow when reading importance\n");
            return false; // Недостаточно данных
        }
        
        // Восстанавливаем importance
        float importance = *(float*)(buffer + offset);
        offset += sizeof(float);
        
        if (offset + sizeof(uint32_t) > buffer_size) {
            printf("Error: MemorySystem deserialize - buffer underflow when reading emotion length\n");
            return false; // Недостаточно данных
        }
        
        // Восстанавливаем длину строки emotion
        uint32_t emotion_len = *(uint32_t*)(buffer + offset);
        offset += sizeof(uint32_t);
        
        if (offset + emotion_len + 1 > buffer_size) {
            printf("Error: MemorySystem deserialize - buffer underflow when reading emotion string\n");
            return false; // Недостаточно данных
        }
        
        // Восстанавливаем строку emotion
        std::string emotion((char*)(buffer + offset));
        offset += emotion_len + 1;
        
        if (offset + sizeof(uint32_t) + sizeof(LifecycleInfo) > buffer_size) {
            printf("Error: MemorySystem deserialize - buffer underflow when reading timestamp and lifecycle\n");
            return false; // Недостаточно данных
        }
        
        // Восстанавливаем timestamp
        uint32_t timestamp = *(uint32_t*)(buffer + offset);
        offset += sizeof(uint32_t);
        
        // Восстанавливаем lifecycle_stage
        LifecycleInfo lifecycle_stage;
        memcpy(&lifecycle_stage, buffer + offset, sizeof(LifecycleInfo));
        offset += sizeof(LifecycleInfo);
        
        // Восстанавливаем embedding
        Embedding embedding;
        if (offset + EMBEDDING_DIM * sizeof(float) > buffer_size) {
            printf("Error: MemorySystem deserialize - buffer underflow when reading embedding\n");
            return false; // Недостаточно данных
        }
        
        for (int j = 0; j < EMBEDDING_DIM; j++) {
            embedding.data[j] = *(float*)(buffer + offset);
            offset += sizeof(float);
        }
        
        if (offset + sizeof(uint32_t) > buffer_size) {
            printf("Error: MemorySystem deserialize - buffer underflow when reading context size\n");
            return false; // Недостаточно данных
        }
        
        // Восстанавливаем количество элементов в context
        uint32_t context_size = *(uint32_t*)(buffer + offset);
        offset += sizeof(uint32_t);
        
        std::unordered_map<std::string, float> context;
        
        // Восстанавливаем элементы контекста
        for (uint32_t j = 0; j < context_size; j++) {
            if (offset + sizeof(uint32_t) > buffer_size) {
                printf("Error: MemorySystem deserialize - buffer underflow when reading context key length\n");
                return false; // Недостаточно данных
            }
            
            // Восстанавливаем длину ключа
            uint32_t key_len = *(uint32_t*)(buffer + offset);
            offset += sizeof(uint32_t);
            
            if (offset + key_len + 1 > buffer_size) {
                printf("Error: MemorySystem deserialize - buffer underflow when reading context key\n");
                return false; // Недостаточно данных
            }
            
            // Восстанавливаем ключ
            std::string key((char*)(buffer + offset));
            offset += key_len + 1;
            
            if (offset + sizeof(float) > buffer_size) {
                printf("Error: MemorySystem deserialize - buffer underflow when reading context value\n");
                return false; // Недостаточно данных
            }
            
            // Восстанавливаем значение
            float value = *(float*)(buffer + offset);
            offset += sizeof(float);
            
            context[key] = value;
        }
        
        // Создаем и добавляем воспоминание
        MemoryRecord record;
        record.action = MemoryPooledString(action.c_str());
        record.importance = importance;
        record.emotion = MemoryPooledString(emotion.c_str());
        record.lifecycle_stage = lifecycle_stage;
        record.timestamp = timestamp;
        record.embedding = embedding; // Добавляем эмбеддинг
        record.context = context;
        
        memories.push_back(record);
    }

    return true;
}

bool MemorySystem::validate_state() const {
    // Проверяем целочисленные значения
    if (!validate_uint32_range(max_memories, 10000)) { // Максимум 10000 воспоминаний
        printf("Validation error: max_memories out of range: %u\n", (unsigned int)max_memories);
        return false;
    }
    
    if (!validate_uint32_range(retrievals, 1000000)) { // Максимум 1000000 обращений
        printf("Validation error: retrievals out of range: %u\n", (unsigned int)retrievals);
        return false;
    }
    
    if (!validate_uint32_range(consolidations, 1000000)) { // Максимум 1000000 консолидаций
        printf("Validation error: consolidations out of range: %u\n", (unsigned int)consolidations);
        return false;
    }
    
    // Проверяем размер вектора воспоминаний
    if (memories.size() > max_memories) {
        printf("Validation error: memories size exceeds max_memories: %zu > %u\n",
               memories.size(), (unsigned int)max_memories);
        return false;
    }
    
    // Проверяем каждое воспоминание
    for (const auto& memory : memories) {
        // Проверяем важность
        if (!validate_float_range(memory.importance, 0.0f, 1.0f)) {
            printf("Validation error: memory importance out of range: %f\n", memory.importance);
            return false;
        }
        
        // Проверяем, что значение не является NaN
        if (memory.importance != memory.importance) {
            printf("Validation error: memory importance is NaN\n");
            return false;
        }
        
        // Проверяем timestamp
        if (!validate_uint32_range(memory.timestamp, 100000)) { // Максимальное значение времени
            printf("Validation error: memory timestamp out of range: %u\n", (unsigned int)memory.timestamp);
            return false;
        }
        
        // Проверяем эмбеддинг (проверяем, что значения не являются NaN)
        for (int i = 0; i < EMBEDDING_DIM; i++) {
            if (memory.embedding.data[i] != memory.embedding.data[i]) { // Проверка на NaN
                printf("Validation error: memory embedding data[%d] is NaN\n", i);
                return false;
            }
            
            if (!validate_float_range(memory.embedding.data[i], -1.0f, 1.0f)) {
                printf("Validation error: memory embedding data[%d] out of range: %f\n", i, memory.embedding.data[i]);
                return false;
            }
        }
        
        // Проверяем контекст
        for (const auto& ctx_pair : memory.context) {
            if (!validate_float_range(ctx_pair.second, 0.0f, 1.0f)) {
                printf("Validation error: memory context value out of range: %f for key %s\n",
                       ctx_pair.second, ctx_pair.first.c_str());
                return false;
            }
            
            if (ctx_pair.second != ctx_pair.second) { // Проверка на NaN
                printf("Validation error: memory context value is NaN for key %s\n", ctx_pair.first.c_str());
                return false;
            }
        }
    }
    
    return true;
}