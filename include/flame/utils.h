#ifndef FLAME_UTILS_H
#define FLAME_UTILS_H

//std::unordered_map
typedef void* UnorderedMap;

UnorderedMap unorderedMapNew();
int unorderedMapInsert(UnorderedMap map, char* key, void* value);
int unorderedMapContains(UnorderedMap map, char* key);
void* unorderedMapGet(UnorderedMap map, char* key);

//std::vector
typedef void* Vector;

Vector vectorNew();
void vectorPushBack(Vector vec, void* value);
void vectorPopBack(Vector vec);
void* vectorGet(Vector vec, usize index);
usize vectorSize(Vector vec);
void* vectorBack(Vector vec);

#endif /*FLAME_UTILS_H*/