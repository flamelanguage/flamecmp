#include <unordered_map>
#include <vector>
#include <string>

extern "C" {
    //std::unordered_map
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
    void* unorderedMapGet(std::unordered_map<std::string, void*>* map, char* key) {
        auto str = std::string(key);
        if (!map->contains(str)) {
            return nullptr;
        }

        return (*map)[str];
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
    void* vectorGet(std::vector<void*>* vec, size_t index) {
        return (*vec)[index];
    }
    size_t vectorSize(std::vector<void*>* vec) {
        return vec->size();
    }
    void* vectorBack(std::vector<void*>* vec) {
        return vec->back();
    }
}