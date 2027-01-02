#ifndef FLAME_UTILS_H
#define FLAME_UTILS_H

#include "flame/common.h"

//std::unordered_map<char*, void*>
typedef void* UnorderedMap;

UnorderedMap unorderedMapNew();
int unorderedMapInsert(UnorderedMap map, const char* key, const void* value);
int unorderedMapContains(UnorderedMap map, const char* key);
void* unorderedMapGet(UnorderedMap map, const char* key);

//std::unordered_map<usize, void*>
typedef void* UnorderedMapUsize;

UnorderedMap unorderedMapNew();
int unorderedMapUsizeInsert(UnorderedMap map, usize key, const void* value);
int unorderedMapUsizeContains(UnorderedMap map, usize key);
void* unorderedMapUsizeGet(UnorderedMap map, usize key);

//std::vector<void*>
typedef void* Vector;

Vector vectorNew();
void vectorPushBack(Vector vec, void* value);
void vectorPopBack(Vector vec);
void** vectorGet(Vector vec, usize index);
usize vectorSize(Vector vec);
void* vectorBack(Vector vec);
void vectorAppend(Vector dest, Vector src);
void vectorCopy(Vector* out_dest, Vector src);
void vectorResize(Vector vec, usize size);

#endif /*FLAME_UTILS_H*/