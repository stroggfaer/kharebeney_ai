#include "specialized_pools.h"

// Определения статических членов классов
MemoryPool MemorySystemPool::memory_pool;
MemoryPool EmotionSystemPool::emotion_pool;
MemoryPool KnowledgeBasePool::knowledge_pool;
MemoryPool SearchCachePool::search_cache_pool;

// Глобальный экземпляр кэша поиска
SearchCache global_search_cache;