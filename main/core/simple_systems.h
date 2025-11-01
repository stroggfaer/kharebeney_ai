#ifndef SIMPLE_SYSTEMS_H
#define SIMPLE_SYSTEMS_H

#include <stdint.h>
#include <vector>
#include <string>
#include <unordered_map>
#include "embedding.h"  // Добавляем поддержку эмбеддингов
#include "../config.h"
#include "specialized_pools.h"  // Подключаем пулы памяти
#include "error_handling.h"

// Структура для управления строками в пуле памяти
// Структура для управления строками в пуле памяти MemorySystem
struct MemoryPooledString {
    char* data;
    size_t length_;
    size_t capacity;
    
    MemoryPooledString() : data(nullptr), length_(0), capacity(0) {}
    
    MemoryPooledString(const char* str) {
        length_ = str ? strlen(str) : 0;
        capacity = length_ + 1;
        data = (char*)MemorySystemPool::allocate(capacity);
        if (data) {
            strcpy(data, str);
        }
    }
    
    MemoryPooledString(const std::string& str) {
        length_ = str.length();
        capacity = length_ + 1;
        data = (char*)MemorySystemPool::allocate(capacity);
        if (data) {
            strcpy(data, str.c_str());
        }
    }
    
    const char* c_str() const { return data; }
    size_t size() const { return length_; }
    size_t get_length() const { return length_; }
    
    bool operator==(const char* str) const {
        return data && str && strcmp(data, str) == 0;
    }
    
    bool operator==(const std::string& str) const {
        return data && strcmp(data, str.c_str()) == 0;
    }
    
    bool operator==(const MemoryPooledString& other) const {
        return data && other.data && strcmp(data, other.data) == 0;
    }
};

// Структура для управления строками в пуле памяти EmotionSystem
struct EmotionPooledString {
    char* data;
    size_t length_;
    size_t capacity;
    
    EmotionPooledString() : data(nullptr), length_(0), capacity(0) {}
    
    EmotionPooledString(const char* str) {
        length_ = str ? strlen(str) : 0;
        capacity = length_ + 1;
        data = (char*)EmotionSystemPool::allocate(capacity);
        if (data) {
            strcpy(data, str);
        }
    }
    
    EmotionPooledString(const std::string& str) {
        length_ = str.length();
        capacity = length_ + 1;
        data = (char*)EmotionSystemPool::allocate(capacity);
        if (data) {
            strcpy(data, str.c_str());
        }
    }
    
    const char* c_str() const { return data; }
    size_t size() const { return length_; }
    size_t get_length() const { return length_; }
    
    bool operator==(const char* str) const {
        return data && str && strcmp(data, str) == 0;
    }
    
    bool operator==(const std::string& str) const {
        return data && strcmp(data, str.c_str()) == 0;
    }
    
    bool operator==(const EmotionPooledString& other) const {
        return data && other.data && strcmp(data, other.data) == 0;
    }
};

// Структура для управления строками в пуле памяти KnowledgeBase
struct KnowledgePooledString {
    char* data;
    size_t length_;
    size_t capacity;
    
    KnowledgePooledString() : data(nullptr), length_(0), capacity(0) {}
    
    KnowledgePooledString(const char* str) {
        length_ = str ? strlen(str) : 0;
        capacity = length_ + 1;
        data = (char*)KnowledgeBasePool::allocate(capacity);
        if (data) {
            strcpy(data, str);
        }
    }
    
    KnowledgePooledString(const std::string& str) {
        length_ = str.length();
        capacity = length_ + 1;
        data = (char*)KnowledgeBasePool::allocate(capacity);
        if (data) {
            strcpy(data, str.c_str());
        }
    }
    
    const char* c_str() const { return data; }
    size_t size() const { return length_; }
    size_t get_length() const { return length_; }
    
    bool operator==(const char* str) const {
        return data && str && strcmp(data, str) == 0;
    }
    
    bool operator==(const std::string& str) const {
        return data && strcmp(data, str.c_str()) == 0;
    }
    
    bool operator==(const KnowledgePooledString& other) const {
        return data && other.data && strcmp(data, other.data) == 0;
    }
};

// KnowledgeBase
typedef struct {
    KnowledgePooledString action;  // Используем специфичный для KnowledgeBase PooledString
    std::unordered_map<std::string, float> pre_state;
    std::unordered_map<std::string, float> post_state;
    uint32_t timestamp;
} KnowledgeRecord;

class KnowledgeBase {
private:
    std::vector<KnowledgeRecord> knowledge;
    uint32_t max_knowledge;

public:
    KnowledgeBase();
    void record_action(const char* action, const float* pre_state, const float* post_state);
    const std::vector<KnowledgeRecord>& get_knowledge() const { return knowledge; }
};

// DecisionEngine
class DecisionEngine {
private:
    float action_weights[7]; // feed, play, heal, rest, socialize, explore, wait
    float q_table[7][6]; // Q-таблица: 7 действий, 6 состояний
    float learning_rate; // Скорость обучения
    float discount_factor; // Фактор дисконтирования
    float exploration_rate; // Вероятность исследования

public:
    DecisionEngine();
    const float* get_action_weights() const { return action_weights; }
    void update_q_table(int action_idx, float reward, const float* prev_states, const float* curr_states);
    int select_action(const float* states, bool* is_exploration = nullptr) const;
    const char* decide(const float* states, const float* sensor_data, const float* weights, const char* emotional_state);
};

// LifecycleSystem
typedef struct {
    std::string stage_name;
    uint32_t age;
    float biological_age;
    float maturity_level;
} LifecycleInfo;

class LifecycleSystem {
private:
    uint32_t age;
    std::string stage;
    uint32_t last_update;

public:
    LifecycleSystem();
    void update();
    const LifecycleInfo get_current_stage_info() const;
};

// MemorySystem

typedef struct {
    MemoryPooledString action;
    std::unordered_map<std::string, float> context;  // Оставляем как есть, так как это временные данные
    float importance;
    MemoryPooledString emotion;
    LifecycleInfo lifecycle_stage;
    uint32_t timestamp;
    Embedding embedding;  // Добавляем эмбеддинг для семантического поиска
} MemoryRecord;

class MemorySystem {
private:
    std::vector<MemoryRecord> memories;
    uint32_t max_memories;
    uint32_t retrievals;
    uint32_t consolidations;

public:
    MemorySystem();
    void update();
    void store_memory(const char* action, const float* context, float importance,
                     const char* emotion, const LifecycleInfo* lifecycle_stage);
    void store_embedding(const char* action, const Embedding& pre_state_embedding,
                        const Embedding& post_state_embedding, const Embedding& combined_embedding, float importance);
    std::vector<MemoryRecord> search_memories(const char* query) const;
    std::vector<MemoryRecord> search_memories_by_embedding(const Embedding& query_embedding, float threshold = 0.7f) const;
    void get_memory_summary(uint32_t* total, uint32_t* retrievals, uint32_t* consolidations) const;
    
    // Сериализация
    size_t serialize(uint8_t* buffer, size_t buffer_size) const;
    bool deserialize(const uint8_t* buffer, size_t buffer_size);
    
    // Метод валидации состояния
    bool validate_state() const;
};

// Примечание: TemporaryPrompt определен в prompt_systems.h для избежания циклической зависимости

#endif // SIMPLE_SYSTEMS_H