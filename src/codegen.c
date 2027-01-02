#include "flame/lexer.h"
#include "flame/type.h"
#include "flame/error.h"

#include "flame/codegen.h"

Vector scopes;

static const struct {
    const char* name;
    Type type;
} types[PT_MAX] = {
    {"i1", {TYPE_KIND_PRIMITIVE, .primitive = PT_i1}},
    {"i8", {TYPE_KIND_PRIMITIVE, .primitive = PT_i8}},
    {"i16", {TYPE_KIND_PRIMITIVE, .primitive = PT_i16}},
    {"i32", {TYPE_KIND_PRIMITIVE, .primitive = PT_i32}},
    {"i64", {TYPE_KIND_PRIMITIVE, .primitive = PT_i64}},
    {"i128", {TYPE_KIND_PRIMITIVE, .primitive = PT_i128}},
    {"ssize", {TYPE_KIND_PRIMITIVE, .primitive = PT_ssize}},
    {"u1", {TYPE_KIND_PRIMITIVE, .primitive = PT_u1}},
    {"u8", {TYPE_KIND_PRIMITIVE, .primitive = PT_u8}},
    {"u16", {TYPE_KIND_PRIMITIVE, .primitive = PT_u16}},
    {"u32", {TYPE_KIND_PRIMITIVE, .primitive = PT_u32}},
    {"u64", {TYPE_KIND_PRIMITIVE, .primitive = PT_u64}},
    {"u128", {TYPE_KIND_PRIMITIVE, .primitive = PT_u128}},
    {"usize", {TYPE_KIND_PRIMITIVE, .primitive = PT_usize}},
    {"f16", {TYPE_KIND_PRIMITIVE, .primitive = PT_f16}},
    {"bf16", {TYPE_KIND_PRIMITIVE, .primitive = PT_bf16}},
    {"f32", {TYPE_KIND_PRIMITIVE, .primitive = PT_f32}},
    {"f64", {TYPE_KIND_PRIMITIVE, .primitive = PT_f64}},
    {"f128", {TYPE_KIND_PRIMITIVE, .primitive = PT_f128}},
    {"fsize", {TYPE_KIND_PRIMITIVE, .primitive = PT_fsize}},
};

static Node* getNode(Node* node, usize index) {
    return node->nodes + index;
}

void addType(const char* name, Type* type) {
    unorderedMapInsert(((Scope*)vectorBack(scopes))->types, name, type);
}

void unexpectedNode(Node* node) {
    char buffer[256];
    sprintf(buffer, "Unexpected node with type '%d'", node->type);
    error(
        buffer,
        node->token->linestart,
        node->token->line,
        node->token->column,
        node->token->length
    );
}

void expectNode(Node* node, enum NodeType type) {
    if (node->type != type) {
        unexpectedNode(node);
    }
}

void buildDeclInstruction(Node* node) {
    expectNode(node, NODE_TYPE_DECL_INSTRUCTION);

    Node* child = get(node, 0);

    if (child->type == NODE_TYPE_STRUCT)
        buildStruct(child);
    else if (child->type == NODE_TYPE_UNION)
        buildUnion(child);
    else if (child->type == NODE_TYPE_USING)
        buildUsing();
    else if (child->type == NODE_TYPE_FUNCTION)
        buildFunction();
}

Value* buildNode(Node* node) {
    expectNode(node, NODE_TYPE_NODE);

    Node* child = get(node, 0);

    if (child->type == NODE_TYPE_DECL_INSTRUCTION) {
        buildDeclInstruction(child);
        return NULL;
    }
    else if (child->type == NODE_TYPE_EXEC_INSTRUCTION) {
        return buildExecInstruction(child);
    }
    else
        unexpectedNode(child);
}

void buildProgram(Node* node) {
    expectNode(node, NODE_TYPE_PROGRAM);

    usize i = 0;
    while (i < node->size) {
        buildNode(get(node, i));
        i++;
    }
}

void codegen(Node* program) {
    scopes = vectorNew();
    pushScope();
    
    for (int i = 0; i < PT_MAX; i++) {
        addType(types[i].name, &types[i].type); 
    }

    buildProgram(program);

    popScope();
}

void popScope() {
    Vector back = vectorBack(scopes);

    usize i = 0;
    usize size = vectorSize(back);
    while (i < size) {
        free(vectorGet(back, i));
    }

    vectorPopBack(scopes);
}
void* flmalloc(usize size) {
    void* memory = malloc(size);
    Scope* scope = vectorBack(scopes);
    vectorPushBack(scope->pointers, memory);

    return memory;
}
Scope* pushScope() {
    Scope* scope = malloc(sizeof(Scope));
    vectorPushBack(scopes, scope);
    return scope;
}