#ifndef SPECIALIZED_POOLS_H
#define SPECIALIZED_POOLS_H

#include <stdint.h>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <esp_timer.h>

// Структура для управления пулом памяти
class MemoryPool {
private:
    uint8_t* pool;
    size_t pool_size;
    size_t used_size;
    bool initialized;

public:
    MemoryPool() : pool(nullptr), pool_size(0), used_size(0), initialized(false) {}

    bool init(size_t size) {
        if (initialized) {
            return false; // Пул уже инициализирован
        }
        
        pool = (uint8_t*)malloc(size);
        if (!pool) {
            return false;
        }
        
        pool_size = size;
        used_size = 0;
        initialized = true;
        return true;
    }

    void* allocate(size_t size) {
        if (!initialized || size == 0) {
            return nullptr;
        }

        // Выравнивание размера по 4 байта
        size = (size + 3) & ~3;

        if (used_size + size > pool_size) {
            return nullptr; // Недостаточно памяти
        }

        void* ptr = pool + used_size;
        used_size += size;
        return ptr;
    }

    void reset() {
        if (initialized) {
            used_size = 0;
        }
    }

    size_t get_used_size() const {
        return used_size;
    }

    size_t get_total_size() const {
        return pool_size;
    }

    ~MemoryPool() {
        if (pool) {
            free(pool);
            pool = nullptr;
        }
        initialized = false;
    }
};

// Пул памяти для MemorySystem (до 50KB)
class MemorySystemPool {
private:
    static MemoryPool memory_pool;
    static const size_t POOL_SIZE = 50 * 1024; // 50KB

public:
    static bool init() {
        return memory_pool.init(POOL_SIZE);
    }

    static void* allocate(size_t size) {
        return memory_pool.allocate(size);
    }

    static void reset() {
        memory_pool.reset();
    }

    static size_t get_used_size() {
        return memory_pool.get_used_size();
    }

    static size_t get_total_size() {
        return memory_pool.get_total_size();
    }
};

// Пул памяти для EmotionSystem (до 10KB)
class EmotionSystemPool {
private:
    static MemoryPool emotion_pool;
    static const size_t POOL_SIZE = 10 * 1024; // 10KB

public:
    static bool init() {
        return emotion_pool.init(POOL_SIZE);
    }

    static void* allocate(size_t size) {
        return emotion_pool.allocate(size);
    }

    static void reset() {
        emotion_pool.reset();
    }

    static size_t get_used_size() {
        return emotion_pool.get_used_size();
    }

    static size_t get_total_size() {
        return emotion_pool.get_total_size();
    }
};

// Пул памяти для KnowledgeBase (до 20KB)
class KnowledgeBasePool {
private:
    static MemoryPool knowledge_pool;
    static const size_t POOL_SIZE = 20 * 1024; // 20KB

public:
    static bool init() {
        return knowledge_pool.init(POOL_SIZE);
    }

    static void* allocate(size_t size) {
        return knowledge_pool.allocate(size);
    }

    static void reset() {
        knowledge_pool.reset();
    }

    static size_t get_used_size() {
        return knowledge_pool.get_used_size();
    }

    static size_t get_total_size() {
        return knowledge_pool.get_total_size();
    }
};

// Пул памяти для кэширования поиска (до 10KB)
class SearchCachePool {
private:
    static MemoryPool search_cache_pool;
    static const size_t POOL_SIZE = 10 * 1024; // 10KB

public:
    static bool init() {
        return search_cache_pool.init(POOL_SIZE);
    }

    static void* allocate(size_t size) {
        return search_cache_pool.allocate(size);
    }

    static void reset() {
        search_cache_pool.reset();
    }

    static size_t get_used_size() {
        return search_cache_pool.get_used_size();
    }

    static size_t get_total_size() {
        return search_cache_pool.get_total_size();
    }
};

// Структура для кэширования результатов поиска
struct SearchCacheEntry {
    uint32_t query_hash;        // Хэш запроса
    uint32_t timestamp;         // Время создания
    float similarity_threshold; // Порог схожести
    uint32_t result_count;      // Количество результатов
    void* results_data;         // Указатель на данные результатов
    size_t data_size;           // Размер данных
};

// Класс для управления кэшем поиска
class SearchCache {
private:
    static const uint32_t MAX_CACHE_ENTRIES = 50; // Максимум 50 записей
    static const uint32_t CACHE_TTL_MS = 5000;    // Время жизни 5 секунд

    SearchCacheEntry* entries;
    uint32_t entry_count;
    uint32_t next_index;

    static uint32_t hash_embedding(const float* data, int dim) {
        uint32_t hash = 0;
        for (int i = 0; i < dim; i++) {
            uint32_t float_bits = *reinterpret_cast<const uint32_t*>(&data[i]);
            hash = hash * 31 + float_bits;
        }
        return hash;
    }

public:
    SearchCache() : entries(nullptr), entry_count(0), next_index(0) {}

    bool init() {
        if (!SearchCachePool::init()) {
            return false;
        }

        entries = static_cast<SearchCacheEntry*>(
            SearchCachePool::allocate(MAX_CACHE_ENTRIES * sizeof(SearchCacheEntry))
        );

        if (!entries) {
            return false;
        }

        memset(entries, 0, MAX_CACHE_ENTRIES * sizeof(SearchCacheEntry));
        return true;
    }

    void cleanup_expired() {
        if (!entries) return; // Проверяем, что entries инициализированы
        
        uint32_t current_time = esp_timer_get_time() / 1000;

        for (uint32_t i = 0; i < MAX_CACHE_ENTRIES; i++) {
            if (entries[i].timestamp > 0 &&
                (current_time - entries[i].timestamp) > CACHE_TTL_MS) {
                // Освобождаем данные результатов
                if (entries[i].results_data) {
                    // Данные будут освобождены при сбросе пула
                    entries[i].results_data = nullptr;
                }
                memset(&entries[i], 0, sizeof(SearchCacheEntry));
                entry_count = (entry_count > 0) ? entry_count - 1 : 0;
            }
        }
    }

    SearchCacheEntry* find(uint32_t query_hash, float threshold) {
        if (!entries) return nullptr; // Проверяем, что entries инициализированы
        
        cleanup_expired();

        for (uint32_t i = 0; i < MAX_CACHE_ENTRIES; i++) {
            if (entries[i].query_hash == query_hash &&
                fabs(entries[i].similarity_threshold - threshold) < 0.001f) {
                return &entries[i];
            }
        }
        return nullptr;
    }

    bool store(uint32_t query_hash, float threshold, uint32_t result_count,
               const void* results_data, size_t data_size) {
        if (!entries) return false; // Проверяем, что entries инициализированы
        
        cleanup_expired();

        // Проверяем, что размер данных не превышает доступный объем кэша
        size_t current_cache_usage = SearchCachePool::get_used_size();
        size_t available_space = SearchCachePool::get_total_size() - current_cache_usage;
        
        if (data_size > available_space / 2) { // Ограничиваем размер данных до половины свободного места
            return false; // Недостаточно места для сохранения
        }

        // Если кэш полон, находим старейшую запись
        if (entry_count >= MAX_CACHE_ENTRIES) {
            uint32_t oldest_index = 0;
            uint32_t oldest_time = UINT32_MAX;

            for (uint32_t i = 0; i < MAX_CACHE_ENTRIES; i++) {
                if (entries[i].timestamp < oldest_time) {
                    oldest_time = entries[i].timestamp;
                    oldest_index = i;
                }
            }
            next_index = oldest_index;
        }

        // Выделяем память для данных результатов
        void* cached_data = SearchCachePool::allocate(data_size);
        if (!cached_data) {
            return false; // Недостаточно памяти
        }

        memcpy(cached_data, results_data, data_size);

        // Сохраняем запись
        entries[next_index].query_hash = query_hash;
        entries[next_index].timestamp = esp_timer_get_time() / 1000;
        entries[next_index].similarity_threshold = threshold;
        entries[next_index].result_count = result_count;
        entries[next_index].results_data = cached_data;
        entries[next_index].data_size = data_size;

        next_index = (next_index + 1) % MAX_CACHE_ENTRIES;
        if (entry_count < MAX_CACHE_ENTRIES) {
            entry_count++;
        }

        return true;
    }

    // Метод для очистки кэша при низкой памяти
    void clear_if_low_memory() {
        if (!entries) return;
        
        size_t used_memory = SearchCachePool::get_used_size();
        size_t total_memory = SearchCachePool::get_total_size();
        
        // Если используется более 80% памяти кэша, очищаем кэш
        if (total_memory > 0 && (used_memory * 100 / total_memory) > 80) {
            clear();
        }
    }

    void clear() {
        SearchCachePool::reset();
        memset(entries, 0, MAX_CACHE_ENTRIES * sizeof(SearchCacheEntry));
        entry_count = 0;
        next_index = 0;
    }

    uint32_t get_hit_count() const {
        return entry_count;
    }
};

// Глобальный экземпляр кэша поиска
extern SearchCache global_search_cache;

// Макросы для удобного использования пулов
#define MEMORY_POOL_ALLOC(size) MemorySystemPool::allocate(size)
#define EMOTION_POOL_ALLOC(size) EmotionSystemPool::allocate(size)
#define KNOWLEDGE_POOL_ALLOC(size) KnowledgeBasePool::allocate(size)
#define SEARCH_CACHE_ALLOC(size) SearchCachePool::allocate(size)

// Функция для безопасного получения кэша с проверкой
inline SearchCache* get_safe_search_cache() {
    return &global_search_cache;
}

#endif // SPECIALIZED_POOLS_H