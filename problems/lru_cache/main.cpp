#include <iostream>
#include <list>
#include <mutex>
#include <concepts>
#include <utility>
#include <functional>
#include <optional>
#include <unordered_map>


template <typename T>
concept Hashable = requires(T var) {
    { std::hash<T>{}(var) } -> std::convertible_to<size_t>;
};

template <Hashable KeyT, typename ValT>
class LruCache {
private:
    size_t capacity;
    std::list<std::pair<KeyT, ValT>> container;
    std::unordered_map<KeyT, typename std::list<std::pair<KeyT, ValT>>::iterator> lookup_map;

    // RAII based race-condition railguards
    std::mutex mtx;

public:
    LruCache(const int size)
    {
        if (size <= 0) [[unlikely]] {
            throw std::invalid_argument("Cannot create LRU cache with size <= 0.");
        }

        capacity = size;
        lookup_map.reserve(size);
    }

    void insert(const KeyT& key, const ValT& value)
    {
        std::lock_guard<std::mutex> guard(mtx);

        auto it = lookup_map.find(key);
        if (it != lookup_map.end()) {
            it->second->second = value;
            container.splice(container.end(), container, it->second);
            return;
        }

        if (container.size() == capacity) {
            const auto& [_key, _value] = container.front();
            container.pop_front();
            lookup_map.erase(_key);
        }

        container.push_back({key, value});
        lookup_map.insert({key, --container.end()});
    }

    std::optional<ValT> get(const KeyT& key)
    {
        std::lock_guard<std::mutex> guard(mtx);

        auto it = lookup_map.find(key);
        if (it == lookup_map.end()) {
            std::cout << "Cannot find the value" << std::endl;
            return std::nullopt;
        }

        container.splice(container.end(), container, it->second);
        return it->second->second;
    }

    bool remove(const KeyT& key)
    {
        std::lock_guard<std::mutex> guard(mtx);

        auto it = lookup_map.find(key);
        if (it == lookup_map.end()) {
            std::cout << "Cannot find the value" << std::endl;
            return false;
        }

        container.erase(it->second);
        lookup_map.erase(key);
        return true;
    }
};

int main()
{
    const size_t size = 5;

    LruCache<int, int> lru_cache(size);
    lru_cache.insert(1, 10);
    lru_cache.insert(2, 20);
    lru_cache.insert(3, 30);
    lru_cache.insert(4, 40);
    lru_cache.insert(1, 50);
    std::cout << lru_cache.get(2).value() << std::endl;

    bool res = lru_cache.remove(2);
    std::cout << lru_cache.get(2).value_or(-1) << std::endl;

    return 0;
}