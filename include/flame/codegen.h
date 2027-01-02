#ifndef FLAME_CODEGEN_H
#define FLAME_CODEGEN_H

#include "flame/parser.h"
#include "flame/utils.h"
#include "flame/type.h"

typedef void* SourceValue;

typedef struct Scope {
    UnorderedMap types;  //<char*, Type*>

    Vector pointers; //<Vector<void*>>
} Scope;

typedef struct Value {
    SourceValue src;
    Type* type;
} Value;

extern Vector scopes;

void codegen(Node* program);
void popScope();
void* flmalloc(usize size);

#endif /* FLAME_CODEGEN_H */