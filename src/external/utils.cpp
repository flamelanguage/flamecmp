#include <cstddef>
#include <unordered_map>
#include <vector>
#include <string>

extern "C" {
    //std::unordered_map<std::string, void*>
    void* unorderedMapNew() {
        return new std::unordered_map<std::string, void*>();
    }
    int unordredMapInsert(std::unordered_map<std::string, void*>* map, char* key, void* value) {
        auto str = std::string(key);
        if (map->contains(str)) {
            return 1;
        }

        (*map)[str] = value;
        return 0;
    }
    int unorderedMapContains(std::unordered_map<std::string, void*>* map, char* key) {
        auto str = std::string(key);
        return map->contains(str);
    }
    void* unorderedMapGet(std::unordered_map<std::string, void*>* map, const char* key) {
        auto str = std::string(key);
        if (!map->contains(str)) {
            return nullptr;
        }

        return (*map)[str];
    }

    //std::unordered_map<size_t, void*>
    void* unorderedMapUsizeNew() {
        return new std::unordered_map<size_t, void*>();
    }
    int unordredMapUsizeInsert(std::unordered_map<size_t, void*>* map, size_t key, void* value) {
        if (map->contains(key)) {
            return 1;
        }

        (*map)[key] = value;
        return 0;
    }
    int unorderedMapUsizeContains(std::unordered_map<size_t, void*>* map, size_t key) {
        return map->contains(key);
    }
    void* unorderedUsizeMapGet(std::unordered_map<size_t, void*>* map, size_t key) {
        if (!map->contains(key)) {
            return nullptr;
        }

        return (*map)[key];
    }

    //std::vector
    void* vectorNew() {
        return new std::vector<void*>();
    }
    void vectorPushBack(std::vector<void*>* vec, void* value) {
        vec->push_back(value);
    }
    void vectorPopBack(std::vector<void*>* vec) {
        return vec->pop_back();
    }
    void** vectorGet(std::vector<void*>* vec, size_t index) {
        return &((*vec)[index]);
    }
    size_t vectorSize(std::vector<void*>* vec) {
        return vec->size();
    }
    void* vectorBack(std::vector<void*>* vec) {
        return vec->back();
    }
}