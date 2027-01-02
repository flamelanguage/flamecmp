#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "flame/common.h"
#include "flame/lexer.h"
#include "flame/parser.h"
#include "flame/utils.h"
#include "flame/error.h"

#include "flame/analyzer.h"

Vector types;     //std::vector<std::unordered_map<char*, Type*>>
Vector variables; //std::vector<std::unordered_map<char*, Operand*>>

Vector namespaces;       //std::vector<char*>
Vector using_namespaces; //std::vector<std::vector<char*>>
Vector using_names;      //std::vector<std::vector<char*>>

Token* current_token;

//Forward declarations:
Type* analyzeType(Node* node);
Operand* analyzeExprStep1(Node* node);
Operand* analyzeExprStep2(Node* node);
Operand* analyzeExprStep3(Node* node);
Operand* analyzeExprStep4(Node* node);
Operand* analyzeExprStep5(Node* node);
Operand* analyzeExprStep6(Node* node);
Operand* analyzeExprStep7(Node* node);
Operand* analyzeExprStep8(Node* node);
Operand* analyzeExprStep9(Node* node);
Operand* analyzeExprStep10(Node* node);
Operand* analyzeExprStep11(Node* node);
Operand* analyzeOperand(Node* node);
Operand* analyzePostfixUnary(Node* node);
Operand* analyzeExpression(Node* node);
Operand* analyzeExecInstr(Node* node);
void toStrType(Type* type, char* buffer);
void toStrTypes(const Vector vector, char* buffer);
bool compare(Type* from, Type* to);
Operand* analyzeVarDecl(Node* node) ;
Vector analyzeParameters(Node* node);
[[noreturn]] void analyzerError(const char* msg);
Instruction* analyzeDeclInstr(Node* node);

static struct {
    Type type;
    const char* name;
} primitives[] = {
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_i1, .name = "i1"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_i8, .name = "i8"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_i16, .name = "i16"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_i32, .name = "i32"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_i64, .name = "i64"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_i128, .name = "i128"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_u1, .name = "u1"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_u8, .name = "u8"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_u16, .name = "u16"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_u32, .name = "u32"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_u64, .name = "u64"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_u128, .name = "u128"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_f16, .name = "f16"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_bf16, .name = "bf16"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_f32, .name = "f32"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_f64, .name = "f64"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_f128, .name = "f128"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_usize, .name = "usize"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_ssize, .name = "ssize"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_fsize, .name = "fsize"},
    {.type.kind = TYPE_KIND_PRIMITIVE, .type.primitive = PT_void, .name = "void"}
};

// Helpers

//name: std::vector<const char*>
char* nameToStr(Vector name) {
    usize size = vectorSize(name);
    usize length = 1;

    usize i = 0;
    while (i < size) {
        length += strlen(*vectorGet(name, i)) + 2;
        i++;
    }

    char* ret = malloc(length);
    ret[0] = '\0';

    i = 0;
    while (i < size) {
        strcat(ret, *vectorGet(name, i));
        strcat(ret, ":");
        i++;
    }

    ret[strlen(ret) - 1] = '\0';

    return ret;
}

char* tokenToStr(Token* token) {
    char* ret = malloc(token->length + 1);
    memcpy(ret, token->tokenstart, token->length);
    ret[token->length] = '\0';

    return ret;
}

//name: std::vector<const char*>
Operand* getVariable(Vector name) {
    const char* str = nameToStr(name);

    usize i = 0;
    usize size = vectorSize(types);
    while (i < size) {
        UnorderedMap map = *vectorGet(types, i);
        Operand* var = unorderedMapGet(map, str);

        if (var)
            return var;

        i++;
    }

    char buffer[256];
    sprintf(buffer, "Unknown variable '%s'", str);
    analyzerError(buffer);
}

void newContext() {
    vectorPushBack(types, unorderedMapNew());
    vectorPushBack(variables, unorderedMapNew());
}

//name: std::vector<const char*>
Type* getType(Vector name) {
    const char* str = nameToStr(name);

    usize i = 0;
    usize size = vectorSize(types);
    while (i < size) {
        UnorderedMap map = *vectorGet(types, i);
        Type* type = unorderedMapGet(map, str);

        if (type)
            return type;

        i++;
    }

    char buffer[256];
    sprintf(buffer, "Unknown type '%s'", str);
    analyzerError(buffer);
}

//name: std::vector<const char*>
void addType(Vector name, Type* type) {
    const char* str = nameToStr(name);

    usize i = 0;
    usize size = vectorSize(types);
    while (i < size) {
        UnorderedMap map = *vectorGet(types, i);
        Type* typ = unorderedMapGet(map, str);

        if (typ) {
            char buffer[256];
            sprintf(buffer, "Type '%s' already exists", str);
            error(
                buffer,
                current_token->linestart,
                current_token->line,
                current_token->column,
                current_token->length
            );
        }

        i++;
    }

    UnorderedMap map = vectorBack(types);
    unorderedMapInsert(map, str, type);
}

//name: std::vector<const char*>
void addVariable(Vector name, Operand* value) {
    const char* str = nameToStr(name);

    usize i = 0;
    usize size = vectorSize(types);
    while (i < size) {
        UnorderedMap map = *vectorGet(types, i);
        Operand* val = unorderedMapGet(map, str);

        if (val) {
            char buffer[256];
            sprintf(buffer, "Variable '%s' already exists", str);
            error(
                buffer,
                current_token->linestart,
                current_token->line,
                current_token->column,
                current_token->length
            );
        }

        i++;
    }

    UnorderedMap map = vectorBack(types);
    unorderedMapInsert(map, str, value);
}

static Node* getNode(Node* node, usize index) {
    return node->nodes + index;
}

Type* voidType() {
    Type* t = malloc(sizeof(Type));
    t->kind = TYPE_KIND_PRIMITIVE;
    t->primitive = PT_void;
    return t;
}

[[noreturn]] void unexpectedNode(Node* node) {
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
    current_token = node->token;
    if (node->type != type) {
        unexpectedNode(node);
    }
}

Vector getIdentifier(Node* node) {
    expectNode(node, NODE_TYPE_IDENTIFIER);

    Vector ret = vectorNew(); //std::vector<const char*>
    usize i = 0;
    while (i < node->size) {
        vectorPushBack(ret, tokenToStr(getNode(node, i)->token));
        i++;
    }

    return ret;
}

Type* getArray(usize size, Type* type) {
    Type* arr = malloc(sizeof(Type));
    arr->kind = TYPE_KIND_BUFFER;
    arr->buffer.source_type = type;
    arr->buffer.is_num = true;
    arr->buffer.num_size = size;

    return arr;
}

Vector argsToTypes(Vector args) { //std::vector<Expression*> -> std::vector<Type*>
    Vector types = vectorNew();

    usize i = 0;
    usize size = vectorSize(args);
    while (i < size) {
        Expression* expr = *vectorGet(args, i);
        vectorPushBack(types, expr->type);
    }

    return types;
}

[[noreturn]] void analyzerError(const char* msg) {
    error(
        msg,
        current_token->linestart,
        current_token->line,
        current_token->column,
        current_token->length
    );
}

[[noreturn]] void incompatibleTypes(Type* t1, Type* t2) {
    char buffer[1024];

    char t1_str[1024];
    toStrType(t1, t1_str);

    char t2_str[1024];
    toStrType(t2, t2_str);

    sprintf(buffer, "Incompatible types: '%s', '%s'", t1_str, t2_str);
    analyzerError(buffer);
};

void toStrTypes(const Vector vector, char* buffer) {
    /* To convert vector to a {',' a} */
    if (vector == NULL) return;
    usize length = vectorSize(vector);
    if (length > 0) {
        toStrType(*vectorGet(vector, 0), buffer);
        for (usize i = 1; i < length; i++) {
            strcat(buffer, ", ");
            toStrType(*vectorGet(vector, i), buffer);
        }
    }
}

void toStrType(Type* type, char* buffer) {
    Type* ptr = type;
    while (true) {
        if (ptr->kind == TYPE_KIND_TUPLE) {
            strcat(buffer, "(");
            toStrTypes(ptr->tuple, buffer);
            strcat(buffer, ")");

            break;
        }
        else if (ptr->kind == TYPE_KIND_PRIMITIVE) {
            if      (ptr->primitive == PT_i1) strcat(buffer, "i1");
            else if (ptr->primitive == PT_i8) strcat(buffer, "i8");
            else if (ptr->primitive == PT_i16) strcat(buffer, "i16");
            else if (ptr->primitive == PT_i32) strcat(buffer, "i32");
            else if (ptr->primitive == PT_i64) strcat(buffer, "i64");
            else if (ptr->primitive == PT_i128) strcat(buffer, "i128");
            else if (ptr->primitive == PT_ssize) strcat(buffer, "ssize");
            else if (ptr->primitive == PT_u1) strcat(buffer, "u1");
            else if (ptr->primitive == PT_u8) strcat(buffer, "u8");
            else if (ptr->primitive == PT_u16) strcat(buffer, "u16");
            else if (ptr->primitive == PT_u32) strcat(buffer, "u32");
            else if (ptr->primitive == PT_u64) strcat(buffer, "u64");
            else if (ptr->primitive == PT_u128) strcat(buffer, "u128");
            else if (ptr->primitive == PT_usize) strcat(buffer, "usize");
            else if (ptr->primitive == PT_f16) strcat(buffer, "f16");
            else if (ptr->primitive == PT_bf16) strcat(buffer, "bf16");
            else if (ptr->primitive == PT_f32) strcat(buffer, "f32");
            else if (ptr->primitive == PT_f64) strcat(buffer, "f64");
            else if (ptr->primitive == PT_f128) strcat(buffer, "f128");
            else if (ptr->primitive == PT_fsize) strcat(buffer, "fsize");
            else if (ptr->primitive == PT_void) strcat(buffer, "void");
        }
        else if (ptr->kind == TYPE_KIND_REFERENCE) {
            strcat(buffer, "&");
            toStrType(ptr->source_type, buffer);
            
        }
        else if (ptr->kind == TYPE_KIND_POINTER) {
            strcat(buffer, "'");
            toStrType(ptr->source_type, buffer);
        }
        else if (ptr->kind == TYPE_KIND_STRUCT) {
            strcat(buffer, "{");
            toStrTypes(ptr->struct_type.types, buffer);
            strcat(buffer, "}");
        }
        else if (ptr->kind == TYPE_KIND_UNION) {
            strcat(buffer, "{");
            toStrTypes(ptr->struct_type.types, buffer);
            strcat(buffer, "}?");
        }
        else if (ptr->kind == TYPE_KIND_BUFFER) {
            strcat(buffer, "[");
            toStrType(ptr->buffer.source_type, buffer);
            strcat(buffer, "]");
        }
        else if (ptr->kind == TYPE_KIND_FN_TYPE) {
            strcat(buffer, "fn(");
            toStrTypes(ptr->fn_type.parameters, buffer);
            strcat(buffer, ")");
            toStrType(ptr->fn_type.ret, buffer);
        }
    }
}

static bool isVoid(Type* type) {
    return !type || (type->kind == TYPE_KIND_PRIMITIVE && type->primitive == PT_void);
}

//from, to: std::vector<Type*>
static bool compareTypes(Vector from, Vector to) {
    usize size = vectorSize(from);
    if (size != vectorSize(to))
        return false;

    usize i = 0;
    while (i < size) {
        if (!compare(*vectorGet(from, i), *vectorGet(to, i)))
            return false;
        i++;
    }

    return true;
}

static bool compareSame(Type* from, Type* to);

static bool compareReferenced(Type* from, Type* to) {
    if (from->kind == TYPE_KIND_BUFFER && to->kind == TYPE_KIND_BUFFER)
        return compareSame(from->buffer.source_type, to->buffer.source_type);

    return compareSame(from, to);
}

static bool compareSame(Type* from, Type* to) {
    if (from == to)
        return true;
    if (isVoid(from) || isVoid(to))
        return isVoid(from) && isVoid(to);
    if (from->kind != to->kind)
        return false;

    switch (from->kind) {
        case TYPE_KIND_PRIMITIVE:
            return from->primitive == to->primitive;
        case TYPE_KIND_REFERENCE:
            return compareReferenced(from->source_type, to->source_type);
        case TYPE_KIND_POINTER:
            return compareSame(from->source_type, to->source_type);
        case TYPE_KIND_BUFFER: break;
        case TYPE_KIND_PACKED:
        case TYPE_KIND_STRUCT:
            return compareTypes(from->struct_type.types, to->struct_type.types);
        case TYPE_KIND_UNION:
            return compareTypes(from->union_type.types, to->union_type.types);
        case TYPE_KIND_TUPLE:
            return compareTypes(from->tuple, to->tuple);
        case TYPE_KIND_FN_TYPE: {
            Vector from_params = from->fn_type.parameters;
            Vector to_params = to->fn_type.parameters;

            usize size = vectorSize(from_params);
            if (size != vectorSize(to_params))
                return false;

            usize i = 0;
            while (i < size) {
                Parameter* from_param = *vectorGet(from_params, i);
                Parameter* to_param = *vectorGet(to_params, i);
                if (!compareSame(from_param->type, to_param->type))
                    return false;
                i++;
            }

            return compare(from->fn_type.ret, to->fn_type.ret);
        }
        case TYPE_KIND_NONE:
            analyzerError("[Internal] reading non-specific type");
    }

    return false;
}

bool compare(Type* from, Type* to) {
    if (isVoid(to))
        return true;
    if (isVoid(from))
        return false;

    if (compareSame(from, to))
        return true;

    if (to->kind == TYPE_KIND_REFERENCE && compareReferenced(from, to->source_type))
        return true;

    if (from->kind == TYPE_KIND_REFERENCE) {
        if (compareSame(from->source_type, to))
            return true;
        if (to->kind == TYPE_KIND_POINTER && compareSame(from->source_type, to->source_type))
            return true;
    }

    return false;
}

Type* toUnion(Type* a, Type* b) {
    if (compare(a, b))
        return a;

    Type* ret = malloc(sizeof(Type));
    ret->kind = TYPE_KIND_UNION;
    ret->union_type.names = unorderedMapNew();
    ret->union_type.types = vectorNew();
    vectorPushBack(ret->union_type.types, a);
    vectorPushBack(ret->union_type.types, b);

    return ret;
}

Type* normalizeType(Type* type) {
    Type* ret = type;
    while (ret->kind == TYPE_KIND_REFERENCE)
        ret = ret->source_type;

    return ret;
}

// Use operations for operands

Type* useCall(Type* type, Vector params) {
    type = normalizeType(type);

    if (type->kind != TYPE_KIND_FN_TYPE) {
        char buffer[512];

        char type_str[512];
        toStrType(type, type_str);

        char params_str[1024];
        toStrTypes(params, params_str);

        sprintf(buffer, "Cannot do '(%s)(%s)'", type_str, params_str);
        analyzerError(buffer);
    }

    Type calling_type;
    calling_type.kind = TYPE_KIND_FN_TYPE;
    calling_type.fn_type.parameters = params;
    calling_type.fn_type.ret = voidType();

    compare(type, &calling_type);

    return type->fn_type.ret;
}

//name: std::vector<const char*>
Type* useGetField(Type* type, Vector name) {
    type = normalizeType(type);
    const char* str = nameToStr(name);

    if (type->kind != TYPE_KIND_STRUCT || !unorderedMapContains(type->struct_type.names, str)) {
        char buffer[1024];

        char type_str[1024];
        toStrType(type, type_str);

        sprintf(buffer, "Type '%s' has no field '%s'", type_str, str);
        analyzerError(buffer);
    }

    usize index = (usize)unorderedMapGet(type->struct_type.names, str);

    return *vectorGet(type->struct_type.types, index);
}

Type* useGetElement(Type* type) {
    type = normalizeType(type);

    if (type->kind != TYPE_KIND_BUFFER) {
        char buffer[1024];

        char type_str[1024];
        toStrType(type, type_str);

        sprintf(buffer, "Cannot get element of type '%s'", type_str);
        analyzerError(buffer);
    }

    return type->buffer.source_type;
}

Type* useDereference(Type* type) {
    type = normalizeType(type);

    if (type->kind != TYPE_KIND_POINTER) {
        char buffer[1024];

        char type_str[1024];
        toStrType(type, type_str);

        sprintf(buffer, "Cannot dereference type '%s'", type_str);
        analyzerError(buffer);
    }

    return type->source_type;
}

Type* useGetAddress(Type* type) {
    type = normalizeType(type);

    Type* ret = malloc(sizeof(Type));
    ret->kind = TYPE_KIND_REFERENCE;
    ret->source_type = type;

    return ret;
}

Type* usePreInc(Type* type) {
    type = normalizeType(type);

    if (type->kind != TYPE_KIND_PRIMITIVE) {
        char buffer[1024];

        char type_str[1024];
        toStrType(type, type_str);

        sprintf(buffer, "Cannot increment type '%s'", type_str);
        analyzerError(buffer);
    }

    return type;
}

Type* usePreDec(Type* type) {
    type = normalizeType(type);

    if (type->kind != TYPE_KIND_PRIMITIVE) {
        char buffer[1024];

        char type_str[1024];
        toStrType(type, type_str);

        sprintf(buffer, "Cannot decrement type '%s'", type_str);
        analyzerError(buffer);
    }

    return type;
}

// Analyze functions

bool analyzeAccess(Node* node) {
    if (node->type == -1)
        return false;

    expectNode(node, NODE_TYPE_ACCESS);

    if (node->token->keyword == KEYWORD_TYPE_PUBLIC)
        return true;
    else
        return false;
}

bool analyzeInlining(Node* node) {
    if (node->type == -1)
        return false;

    expectNode(node, NODE_TYPE_INLINING);

    if (node->token->keyword == KEYWORD_TYPE_INLINE)
        return true;
    else
        return false;
}

Type* analyzeFnRetType(Node* node) {
    expectNode(node, NODE_TYPE_FN_RET);

    return analyzeType(getNode(node, 0));
}

void voidValue(Operand* expr) {
    expr->kind = OPERAND_KIND_VOID_VALUE;
}

Operand* analyzeElse(Node* node) {
    expectNode(node, NODE_TYPE_ELSE);

    return analyzeExecInstr(getNode(node, 0));
}

Operand* analyzeIf(Node* node) {
    expectNode(node, NODE_TYPE_IF);

    Operand* cond = analyzeExpression(getNode(node, 0));
    Operand* body = analyzeExecInstr(getNode(node, 1));
    Operand* else_body;
    if (getNode(node, 2)->type != -1)
        else_body = analyzeElse(getNode(node, 2));
    else
        else_body = NULL;

    Operand* ret = malloc(sizeof(Instruction));
    ret->kind = OPERAND_KIND_IF;
    ret->instr_if.condition = cond;
    ret->instr_if.if_true = body;
    ret->instr_if.if_false = else_body;

    if (else_body)
        ret->type = toUnion(body->type, else_body->type);
    else
        ret->type = body->type;

    return ret;
}

Instruction* analyzeWhile(Node* node) {
    expectNode(node, NODE_TYPE_WHILE);

    Operand* cond = analyzeExpression(getNode(node, 0));
    Operand* body = analyzeExecInstr(getNode(node, 1));
    Operand* else_body;
    if (node->size > 2 && getNode(node, 2)->type != -1)
        else_body = analyzeElse(getNode(node, 2));
    else
        else_body = NULL;

    Instruction* ret = malloc(sizeof(Instruction));
    ret->kind = INSTRUCTION_KIND_WHILE;
    ret->instr_while.cond = cond;
    ret->instr_while.while_true = body;
    ret->instr_while.if_false = else_body;

    return ret;
}

Instruction* analyzeFunction(Node* node) {
    expectNode(node, NODE_TYPE_FUNCTION);

    Instruction* ret = malloc(sizeof(Instruction));
    ret->kind = INSTRUCTION_KIND_FUNCTION;

    bool is_public = analyzeAccess(getNode(node, 0));
    bool is_inline = analyzeInlining(getNode(node, 1));
    Vector name    = getIdentifier(getNode(node, 2)); //std::vector<const char*>
    Vector params  = analyzeParameters(getNode(node, 3)); //std::vector<Parameter*>
    Type* ret_type;
    if (getNode(node, 4)->type != -1)
        ret_type = analyzeFnRetType(getNode(node, 4));
    else
        ret_type = voidType();

    Operand* body;
    if (getNode(node, 5)->type != -1)
        body = analyzeExecInstr(getNode(node, 5));
    else {
        body = malloc(sizeof(Operand));
        body->kind = OPERAND_KIND_EXPRESSION;
        voidValue(body);
    }

    Type* type = malloc(sizeof(Type));
    type->kind = TYPE_KIND_FN_TYPE;
    type->fn_type.parameters = params;
    type->fn_type.ret        = ret_type;

    Operand* op = malloc(sizeof(Operand));
    op->kind = OPERAND_KIND_FUNCTION;
    op->function = &ret->function;
    op->type = type;

    addVariable(name, op);

    ret->function.body = body;
    ret->function.parameters = params;
    ret->function.is_inline = is_inline;
    ret->function.is_public = is_public;

    return ret;
}

Instruction* analyzeCoroutine(Node* node) {
    expectNode(node, NODE_TYPE_COROUTINE);

    Instruction* ret = malloc(sizeof(Instruction));
    ret->kind = INSTRUCTION_KIND_FUNCTION;

    bool is_public   = analyzeAccess(getNode(node, 0));
    Vector name      = getIdentifier(getNode(node, 1)); //std::vector<const char*>
    Vector params    = analyzeParameters(getNode(node, 2));
    Type* ret_type;
    if (getNode(node, 3)->type != -1)
        ret_type = analyzeFnRetType(getNode(node, 3));
    else
        ret_type = voidType();

    Operand* body;
    if (getNode(node, 4)->type != -1)
        body = analyzeExecInstr(getNode(node, 4));
    else {
        body = malloc(sizeof(Operand));
        body->kind = OPERAND_KIND_EXPRESSION;
        voidValue(body);
    }

    Type* type = malloc(sizeof(Type));
    type->kind = TYPE_KIND_FN_TYPE;
    type->fn_type.parameters = params;
    type->fn_type.ret        = ret_type;

    Operand* op = malloc(sizeof(Operand));
    op->kind = OPERAND_KIND_FUNCTION;
    op->function = &ret->function;
    op->type = type;

    addVariable(name, op);

    ret->function.body = body;
    ret->function.parameters = params;
    ret->function.is_inline = false;
    ret->function.is_public = is_public;

    return ret;
}

Operand* analyzeStringLiteral(Node* node) {
    expectNode(node, NODE_TYPE_STRING_LITERAL);

    Operand* ret = malloc(sizeof(Operand));
    ret->string = tokenToStr(node->token);
    ret->type = getArray(node->token->length, getType("u8"));

    return ret;
}
Operand* analyzeNumberLiteral(Node* node) {
    expectNode(node, NODE_TYPE_NUMBER_LITERAL);

    Operand* ret = malloc(sizeof(Operand));
    ret->number = tokenToStr(node->token);
    ret->type = getType("ssize");

    return ret;
}

Operand* analyzeValue(Node* node) {
    expectNode(node, NODE_TYPE_VALUE);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_STRING_LITERAL)
        return analyzeStringLiteral(child);
    else if (child->type == NODE_TYPE_NUMBER_LITERAL)
        return analyzeNumberLiteral(child);
    else if (child->type == NODE_TYPE_IDENTIFIER)
        return getVariable(getIdentifier(child));
    else if (child->type == NODE_TYPE_EXEC_INSTR)
        return analyzeExecInstr(child);
    else
        unexpectedNode(node);
}

Vector analyzeArgs(Node* node) {
    expectNode(node, NODE_TYPE_ARGS);

    Vector ret = vectorNew();

    usize i = 0;
    while (i < node->size) {
        vectorPushBack(ret, analyzeExpression(getNode(node, i)));
        i++;
    }

    return ret;
}

Operand* analyzeCall(Node* node) {
    expectNode(node, NODE_TYPE_CALL);

    Operand* unary = analyzePostfixUnary(getNode(node, 0));
    Vector   args  = analyzeArgs(getNode(node, 1)); //std::vector<Expression*>

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_CALL;
    ret->call.operand = unary;
    ret->call.args = args;
    ret->type = useCall(unary->type, argsToTypes(args));

    return ret;
}
Operand* analyzeGetField(Node* node) {
    expectNode(node, NODE_TYPE_GET_FIELD);

    Operand* unary = analyzePostfixUnary(getNode(node, 0));
    Vector   name  = getIdentifier(getNode(node, 1)); //std::vector<const char*>

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_FIELD;
    ret->field.operand = unary;
    ret->field.name = name;
    ret->type = useGetField(unary->type, name);

    return ret;
}
Operand* analyzeGetElement(Node* node) {
    expectNode(node, NODE_TYPE_CALL);

    Operand* unary = analyzePostfixUnary(getNode(node, 0));
    Vector   args  = analyzeArgs(getNode(node, 1)); //std::vector<Expression*>

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_ELEMENT;
    ret->call.operand = unary;
    ret->call.args = args;
    ret->type = useGetElement(unary->type);

    return ret;
}
Operand* analyzeDereference(Node* node) {
    expectNode(node, NODE_TYPE_DEREFERENCE);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_DEREFERENCE;
    ret->source_operand = analyzePostfixUnary(getNode(node, 0));
    ret->type = useDereference(ret->source_operand->type);

    return ret;
}
Operand* analyzePostfixUnary(Node* node) {
    expectNode(node, NODE_TYPE_OPERAND);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_CALL)
        return analyzeCall(child);
    else if (child->type == NODE_TYPE_GET_FIELD)
        return analyzeGetField(child);
    else if (child->type == NODE_TYPE_GET_ELEMENT)
        return analyzeGetElement(child);
    else if (child->type == NODE_TYPE_DEREFERENCE)
        return analyzeDereference(child);
    else if (child->type == NODE_TYPE_VALUE)
        return analyzeValue(child);
    else
        unexpectedNode(child);
}

Operand* analyzeGetAddress(Node* node) {
    expectNode(node, NODE_TYPE_GET_ADDRESS);
    
    Node* child = getNode(node, 0);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_ADDRESS;
    ret->source_operand = analyzeOperand(child);
    ret->type = useGetAddress(ret->source_operand->type);

    return ret;
}
Operand* analyzePreInc(Node* node) {
    expectNode(node, NODE_TYPE_GET_ADDRESS);
    
    Node* child = getNode(node, 0);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_PRE_INC;
    ret->source_operand = analyzeOperand(child);
    ret->type = usePreInc(ret->source_operand->type);

    return ret;
}
Operand* analyzePreDec(Node* node) {
    expectNode(node, NODE_TYPE_GET_ADDRESS);
    
    Node* child = getNode(node, 0);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_PRE_DEC;
    ret->source_operand = analyzeOperand(child);
    ret->type = usePreDec(ret->source_operand->type);

    return ret;
}
Operand* analyzeOperand(Node* node) {
    expectNode(node, NODE_TYPE_OPERAND);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_GET_ADDRESS)
        return analyzeGetAddress(child);
    else if (child->type == NODE_TYPE_PRE_INC)
        return analyzePreInc(child);
    else if (child->type == NODE_TYPE_PRE_DEC)
        return analyzePreDec(child);
    else if (child->type == NODE_TYPE_POSTFIX_UNARY)
        return analyzePostfixUnary(child);
    else
        unexpectedNode(child);
}

Operand* analyzeExprMul(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_MUL);

    Operand* op1 = analyzeExprStep11(getNode(node, 0));
    Operand* op2 = analyzeOperand(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_MUL;
    ret->type = op1->type;

    return ret;
}
Operand* analyzeExprDiv(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_DIV);

    Operand* op1 = analyzeExprStep11(getNode(node, 0));
    Operand* op2 = analyzeOperand(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_DIV;
    ret->type = op1->type;

    return ret;
}
Operand* analyzeExprMod(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_MOD);

    Operand* op1 = analyzeExprStep11(getNode(node, 0));
    Operand* op2 = analyzeOperand(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_MOD;
    ret->type = op1->type;

    return ret;
}
Operand* analyzeExprStep11(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_STEP11);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_EXPR_MUL)
        return analyzeExprMul(child);
    else if (child->type == NODE_TYPE_EXPR_DIV)
        return analyzeExprDiv(child);
    else if (child->type == NODE_TYPE_EXPR_MOD)
        return analyzeExprMod(child);
    else if (child->type == NODE_TYPE_OPERAND)
        return analyzeOperand(child);
    else
        unexpectedNode(child);
}

Operand* analyzeExprAdd(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_ADD);

    Operand* op1 = analyzeExprStep10(getNode(node, 0));
    Operand* op2 = analyzeExprStep11(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_ADD;
    ret->type = op1->type;

    return ret;
}
Operand* analyzeExprSub(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_SUB);

    Operand* op1 = analyzeExprStep10(getNode(node, 0));
    Operand* op2 = analyzeExprStep11(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_SUB;
    ret->type = op1->type;

    return ret;
}
Operand* analyzeExprStep10(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_STEP10);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_EXPR_ADD)
        return analyzeExprAdd(child);
    else if (child->type == NODE_TYPE_EXPR_SUB)
        return analyzeExprSub(child);
    else if (child->type == NODE_TYPE_EXPR_STEP11)
        return analyzeExprStep11(child);
    else
        unexpectedNode(child);
}

Operand* analyzeExprShl(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_SHL);

    Operand* op1 = analyzeExprStep9(getNode(node, 0));
    Operand* op2 = analyzeExprStep10(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_SHL;
    ret->type = op1->type;

    return ret;
}
Operand* analyzeExprShr(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_SHR);

    Operand* op1 = analyzeExprStep9(getNode(node, 0));
    Operand* op2 = analyzeExprStep10(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_SHR;
    ret->type = op1->type;

    return ret;
}
Operand* analyzeExprStep9(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_STEP9);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_EXPR_SHL)
        return analyzeExprShl(child);
    else if (child->type == NODE_TYPE_EXPR_SHR)
        return analyzeExprShr(child);
    else if (child->type == NODE_TYPE_EXPR_STEP10)
        return analyzeExprStep10(child);
    else
        unexpectedNode(child);
}

Operand* analyzeExprLess(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_LESS);

    Operand* op1 = analyzeExprStep8(getNode(node, 0));
    Operand* op2 = analyzeExprStep9(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_LESS;
    ret->type = getType("i1");

    return ret;
}
Operand* analyzeExprGreater(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_GREATER);

    Operand* op1 = analyzeExprStep8(getNode(node, 0));
    Operand* op2 = analyzeExprStep9(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_GREATER;
    ret->type = getType("i1");

    return ret;
}
Operand* analyzeExprELess(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_ELESS);

    Operand* op1 = analyzeExprStep8(getNode(node, 0));
    Operand* op2 = analyzeExprStep9(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_ELESS;
    ret->type = getType("i1");

    return ret;
}
Operand* analyzeExprEGreater(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_EGREATER);

    Operand* op1 = analyzeExprStep8(getNode(node, 0));
    Operand* op2 = analyzeExprStep9(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_EGREATER;
    ret->type = getType("i1");

    return ret;
}
Operand* analyzeExprStep8(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_STEP8);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_EXPR_LESS)
        return analyzeExprLess(child);
    else if (child->type == NODE_TYPE_EXPR_GREATER)
        return analyzeExprGreater(child);
    else if (child->type == NODE_TYPE_EXPR_ELESS)
        return analyzeExprELess(child);
    else if (child->type == NODE_TYPE_EXPR_EGREATER)
        return analyzeExprEGreater(child);
    else if (child->type == NODE_TYPE_EXPR_STEP9)
        return analyzeExprStep9(child);
    else
        unexpectedNode(child);
}

Operand* analyzeExprNotEquals(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_NOT_EQUALS);

    Operand* op1 = analyzeExprStep7(getNode(node, 0));
    Operand* op2 = analyzeExprStep8(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_NOT_EQUALS;
    ret->type = getType("i1");

    return ret;
}
Operand* analyzeExprEquals(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_EQUALS);

    Operand* op1 = analyzeExprStep7(getNode(node, 0));
    Operand* op2 = analyzeExprStep8(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_EQUALS;
    ret->type = getType("i1");

    return ret;
}
Operand* analyzeExprStep7(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_STEP7);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_EXPR_NOT_EQUALS)
        return analyzeExprNotEquals(child);
    else if (child->type == NODE_TYPE_EXPR_EQUALS)
        return analyzeExprEquals(child);
    else if (child->type == NODE_TYPE_EXPR_STEP8)
        return analyzeExprStep8(child);
    else
        unexpectedNode(child);
}

Operand* analyzeExprAnd(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_AND);

    Operand* op1 = analyzeExprStep6(getNode(node, 0));
    Operand* op2 = analyzeExprStep7(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_AND;
    ret->type = op1->type;

    return ret;
}
Operand* analyzeExprStep6(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_STEP6);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_EXPR_AND)
        return analyzeExprAnd(child);
    else if (child->type == NODE_TYPE_EXPR_STEP7)
        return analyzeExprStep7(child);
    else
        unexpectedNode(child);
}

Operand* analyzeExprXor(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_XOR);

    Operand* op1 = analyzeExprStep5(getNode(node, 0));
    Operand* op2 = analyzeExprStep6(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_XOR;
    ret->type = op1->type;

    return ret;
}
Operand* analyzeExprStep5(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_STEP5);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_EXPR_XOR)
        return analyzeExprXor(child);
    else if (child->type == NODE_TYPE_EXPR_STEP6)
        return analyzeExprStep6(child);
    else
        unexpectedNode(child);
}

Operand* analyzeExprOr(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_OR);

    Operand* op1 = analyzeExprStep4(getNode(node, 0));
    Operand* op2 = analyzeExprStep5(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_OR;
    ret->type = op1->type;

    return ret;
}
Operand* analyzeExprStep4(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_STEP4);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_EXPR_OR)
        return analyzeExprOr(child);
    else if (child->type == NODE_TYPE_EXPR_STEP5)
        return analyzeExprStep5(child);
    else
        unexpectedNode(child);
}

Operand* analyzeExprLAnd(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_LAND);

    Operand* op1 = analyzeExprStep3(getNode(node, 0));
    Operand* op2 = analyzeExprStep4(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_LAND;
    ret->type = getType("i1");

    return ret;
}

Operand* analyzeExprStep3(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_STEP3);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_EXPR_LAND)
        return analyzeExprLAnd(child);
    else if (child->type == NODE_TYPE_EXPR_STEP4)
        return analyzeExprStep4(child);
    else
        unexpectedNode(child);
}

Operand* analyzeExprLOr(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_LOR);

    Operand* op1 = analyzeExprStep2(getNode(node, 0));
    Operand* op2 = analyzeExprStep3(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_LOR;
    ret->type = getType("i1");

    return ret;
}
Operand* analyzeExprStep2(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_STEP2);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_EXPR_LOR)
        return analyzeExprLOr(child);
    else if (child->type == NODE_TYPE_EXPR_STEP3)
        return analyzeExprStep3(child);
    else
        unexpectedNode(child);
}

Operand* analyzeExprAddEquals(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_ADD_EQUALS);

    Operand* op1 = analyzeExprStep2(getNode(node, 0));
    Operand* op2 = analyzeExprStep1(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_ADD_EQUALS;
    ret->type = op2->type;

    return ret;
}
Operand* analyzeExprSubEquals(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_SUB_EQUALS);

    Operand* op1 = analyzeExprStep2(getNode(node, 0));
    Operand* op2 = analyzeExprStep1(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_SUB_EQUALS;
    ret->type = op2->type;

    return ret;
}
Operand* analyzeExprShlEquals(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_SHL_EQUALS);

    Operand* op1 = analyzeExprStep2(getNode(node, 0));
    Operand* op2 = analyzeExprStep1(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_SHL_EQUALS;
    ret->type = op2->type;

    return ret;
}
Operand* analyzeExprShrEquals(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_SHR_EQUALS);

    Operand* op1 = analyzeExprStep2(getNode(node, 0));
    Operand* op2 = analyzeExprStep1(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_SHR_EQUALS;
    ret->type = op2->type;

    return ret;
}
Operand* analyzeExprAndEquals(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_AND_EQUALS);

    Operand* op1 = analyzeExprStep2(getNode(node, 0));
    Operand* op2 = analyzeExprStep1(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_AND_EQUALS;
    ret->type = op2->type;

    return ret;
}
Operand* analyzeExprOrEquals(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_OR_EQUALS);

    Operand* op1 = analyzeExprStep2(getNode(node, 0));
    Operand* op2 = analyzeExprStep1(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_OR_EQUALS;
    ret->type = op2->type;

    return ret;
}
Operand* analyzeExprXorEquals(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_XOR_EQUALS);

    Operand* op1 = analyzeExprStep2(getNode(node, 0));
    Operand* op2 = analyzeExprStep1(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_XOR_EQUALS;
    ret->type = op2->type;

    return ret;
}
Operand* analyzeExprMulEquals(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_MUL_EQUALS);

    Operand* op1 = analyzeExprStep2(getNode(node, 0));
    Operand* op2 = analyzeExprStep1(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_MUL_EQUALS;
    ret->type = op2->type;

    return ret;
}
Operand* analyzeExprDivEquals(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_DIV_EQUALS);

    Operand* op1 = analyzeExprStep2(getNode(node, 0));
    Operand* op2 = analyzeExprStep1(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_DIV_EQUALS;
    ret->type = op2->type;

    return ret;
}
Operand* analyzeExprModEquals(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_MOD_EQUALS);

    Operand* op1 = analyzeExprStep2(getNode(node, 0));
    Operand* op2 = analyzeExprStep1(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_MOD_EQUALS;
    ret->type = op2->type;

    return ret;
}
Operand* analyzeExprMov(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_MOV);

    Operand* op1 = analyzeExprStep2(getNode(node, 0));
    Operand* op2 = analyzeExprStep1(getNode(node, 1));

    if (!compare(op2->type, op1->type))
        incompatibleTypes(op1->type, op2->type);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_EXPRESSION;
    ret->expr.op1 = op1;
    ret->expr.op2 = op2;
    ret->expr.operation = OPERATION_MOV;
    ret->type = op2->type;

    return ret;
}

Operand* analyzeExprStep1(Node* node) {
    expectNode(node, NODE_TYPE_EXPR_STEP1);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_EXPR_ADD_EQUALS)
        return analyzeExprAddEquals(child);
    else if (child->type == NODE_TYPE_EXPR_SUB_EQUALS)
        return analyzeExprSubEquals(child);
    else if (child->type == NODE_TYPE_EXPR_SHL_EQUALS)
        return analyzeExprShlEquals(child);
    else if (child->type == NODE_TYPE_EXPR_SHR_EQUALS)
        return analyzeExprShrEquals(child);
    else if (child->type == NODE_TYPE_EXPR_AND_EQUALS)
        return analyzeExprAndEquals(child);
    else if (child->type == NODE_TYPE_EXPR_OR_EQUALS)
        return analyzeExprOrEquals(child);
    else if (child->type == NODE_TYPE_EXPR_XOR_EQUALS)
        return analyzeExprXorEquals(child);
    else if (child->type == NODE_TYPE_EXPR_MUL_EQUALS)
        return analyzeExprMulEquals(child);
    else if (child->type == NODE_TYPE_EXPR_DIV_EQUALS)
        return analyzeExprDivEquals(child);
    else if (child->type == NODE_TYPE_EXPR_MOD_EQUALS)
        return analyzeExprModEquals(child);
    else if (child->type == NODE_TYPE_EXPR_MOV)
        return analyzeExprMov(child);
    else if (child->type == NODE_TYPE_EXPR_STEP2)
        return analyzeExprStep2(child);
    else
        unexpectedNode(child);
}

Operand* analyzeExpression(Node* node) {
    expectNode(node, NODE_TYPE_EXPRESSION);

    return analyzeExprStep1(getNode(node, 0));
}

Operand* analyzeOptionalInit(Node* node) {
    expectNode(node, NODE_TYPE_OPTIONAL_INIT);

    Node* child = getNode(node, 0);

    if (child->type == -1)
        return NULL;
    else if (child->type == NODE_TYPE_EXPRESSION)
        return analyzeExpression(child);
    else
        unexpectedNode(node);
}

//out_name: std::vector<const char*>*
Type* analyzeNamedType(Node* node, Vector* out_name) {
    expectNode(node, NODE_TYPE_NAMED_TYPE);

    Vector name = getIdentifier(getNode(node, 0)); //std::vector<const char*>
    Type* ret = analyzeType(getNode(node, 1));

    if (out_name) *out_name = name;
    return ret;
}

//out_name: std::vector<const char*>*
Type* analyzeOptionalNamedType(Node* node, Vector* out_name) {
    expectNode(node, NODE_TYPE_OPTIONAL_NAMED_TYPE);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_NAMED_TYPE) {
        Vector name; //std::vector<const char*>
        Type* type = analyzeNamedType(child, &name);
        
        if (out_name) *out_name = name;
        return type;
    }
    else if (child->type == NODE_TYPE_TYPE) {
        if (out_name) *out_name = NULL;
        return analyzeType(child);
    }
    else
        unexpectedNode(child);
}

//out_name: std::vector<const char*>*
Type* analyzeField(Node* node, Vector* out_name, Operand** out_init) {
    expectNode(node, NODE_TYPE_STRUCT_FIELD);

    Vector name; //std::vector<const char*>
    Type* type = analyzeOptionalNamedType(getNode(node, 0), &name);
    Operand* init = analyzeOptionalInit(getNode(node, 1));

    if (init)
        if (!compare(init->type, type))
            incompatibleTypes(init->type, type);

    if (out_name) *out_name = name;
    if (out_init) *out_init = init;

    return type;
}

Parameter* analyzeParameter(Node* node) {
    expectNode(node, NODE_TYPE_FN_PARAMETER);

    Parameter* ret = malloc(sizeof(Parameter));
    ret->type = analyzeOptionalNamedType(getNode(node, 0), &ret->name);
    ret->default_val = analyzeOptionalInit(getNode(node, 1));

    if (ret->default_val)
        if (!compare(ret->default_val->type, ret->type))
            incompatibleTypes(ret->default_val->type, ret->type);

    return ret;
}

//std::vector<Parameter*>
Vector analyzeParameters(Node* node) {
    expectNode(node, NODE_TYPE_FN_PARAMETERS);
    
    Vector ret = vectorNew(); //std::vector<Parameter*>
    bool has_default = false;

    usize i = 0;
    while (i < node->size) {
        Parameter* param = analyzeParameter(getNode(node, i));

        if (param->default_val)
            has_default = true;
        else if (has_default)
            analyzerError("Parameter without default value after parameter with default value");

        vectorPushBack(ret, param);
        i++;
    }

    return ret;
}

Type* analyzeStructType(Node* node) {
    expectNode(node, NODE_TYPE_STRUCT_TYPE);

    Type* ret = malloc(sizeof(Type));
    ret->kind = TYPE_KIND_STRUCT;
    ret->struct_type.types = vectorNew();
    ret->struct_type.names = unorderedMapNew();
    ret->struct_type.default_values = unorderedMapNew();

    usize i = 0;
    while (i < node->size) {
        Vector name; //std::vector<const char*>
        Operand* init;

        Node* field = getNode(node, i);
        Type* type = analyzeField(field, &name, &init);

        vectorPushBack(ret->struct_type.types, type);
        if (name) unorderedMapInsert(ret->struct_type.names, nameToStr(name), (void*)i);
        if (init) unorderedMapUsizeInsert(ret->struct_type.default_values, i, init);
    }

    return ret;
}

Type* analyzePackedType(Node* node) {
    expectNode(node, NODE_TYPE_STRUCT_TYPE);

    Type* ret = malloc(sizeof(Type));
    ret->kind = TYPE_KIND_PACKED;
    ret->struct_type.types = vectorNew();
    ret->struct_type.names = unorderedMapNew();
    ret->struct_type.default_values = unorderedMapNew();

    usize i = 0;
    while (i < node->size) {
        Vector name; //std::vector<const char*>
        Operand* init;

        Node* field = getNode(node, i);
        Type* type = analyzeField(field, &name, &init);

        vectorPushBack(ret->struct_type.types, type);
        if (name) unorderedMapInsert(ret->struct_type.names, nameToStr(name), (void*)i);
        if (init) unorderedMapUsizeInsert(ret->struct_type.default_values, i, init);
    }

    return ret;
}

Type* analyzeUnionType(Node* node) {
    expectNode(node, NODE_TYPE_UNION_TYPE);

    Type* ret = malloc(sizeof(Type));
    ret->kind = TYPE_KIND_UNION;
    ret->union_type.types = vectorNew();
    ret->union_type.names = unorderedMapNew();

    usize i = 0;
    while (i < node->size) {
        Vector name; //std::vector<const char*>
        Type* type = analyzeOptionalNamedType(getNode(node, i), &name);

        vectorPushBack(ret->union_type.types, type);
        if (name) unorderedMapInsert(ret->union_type.names, nameToStr(name), (void*)i);

        i++;
    }

    return ret;
}

Type* analyzePointer(Node* node) {
    expectNode(node, NODE_TYPE_REFERENCE);

    Type* type = analyzeType(getNode(node, 0));
    if (type->kind == TYPE_KIND_PRIMITIVE && type->primitive == PT_void)
        return type;

    if (type->kind == TYPE_KIND_TUPLE) {
        usize i = 0;
        while (i < vectorSize(type->tuple)) {
            Type* new_type = malloc(sizeof(Type));
            new_type->kind = TYPE_KIND_POINTER;
            new_type->source_type = *vectorGet(type->tuple, i);
            *vectorGet(type->tuple, i) = new_type;
        }
        return type;
    }

    Type* ret = malloc(sizeof(Type));
    ret->kind = TYPE_KIND_POINTER;
    ret->source_type = type;

    return ret;
}

Type* analyzeReference(Node* node) {
    expectNode(node, NODE_TYPE_REFERENCE);

    Type* type = analyzeType(getNode(node, 0));
    if (type->kind == TYPE_KIND_PRIMITIVE && type->primitive == PT_void)
        return type;

    if (type->kind == TYPE_KIND_TUPLE) {
        usize i = 0;
        while (i < vectorSize(type->tuple)) {
            Type* new_type = malloc(sizeof(Type));
            new_type->kind = TYPE_KIND_REFERENCE;
            new_type->source_type = *vectorGet(type->tuple, i);
            *vectorGet(type->tuple, i) = new_type;
        }
        return type;
    }

    Type* ret = malloc(sizeof(Type));
    ret->kind = TYPE_KIND_REFERENCE;
    ret->source_type = type;

    return ret;
}

Type* analyzeBufferType(Node* node) {
    expectNode(node, NODE_TYPE_BUFFER_TYPE);

    Node* expr = getNode(node, 0);
    Operand* size;

    if (expr->type == -1)
        size = analyzeExpression(expr);
    else
        size = NULL;

    Type* type = analyzeType(getNode(node, 1));

    if (type->kind == TYPE_KIND_PRIMITIVE && type->primitive == PT_void)
        return type;

    if (type->kind == TYPE_KIND_TUPLE) {
        usize i = 0;
        while (i < vectorSize(type->tuple)) {
            Type* new_type = malloc(sizeof(Type));
            new_type->kind = TYPE_KIND_BUFFER;
            new_type->buffer.source_type = *vectorGet(type->tuple, i);
            new_type->buffer.size = size;

            *vectorGet(type->tuple, i) = new_type;
        }
        return type;
    }

    Type* ret               = malloc(sizeof(Type));
    ret->kind               = TYPE_KIND_BUFFER;
    ret->buffer.source_type = type;
    ret->buffer.size        = size;

    return ret;
}

Type* analyzeTuple(Node* node) {
    expectNode(node, NODE_TYPE_TUPLE);

    Type* ret = malloc(sizeof(Type));
    ret->kind = TYPE_KIND_TUPLE;
    ret->tuple = vectorNew();

    usize i = 0;
    while (i < node->size) {
        vectorPushBack(ret->tuple, analyzeType(getNode(node, i)));
        i++;
    }

    return ret;
}

Type* analyzeFnType(Node* node) {
    expectNode(node, NODE_TYPE_FN_TYPE);

    Type* ret = malloc(sizeof(Type));
    ret->kind = TYPE_KIND_FN_TYPE;
    ret->fn_type.parameters = analyzeParameters(getNode(node, 0));

    Node* child = getNode(node, 1);
    if (child->type == NODE_TYPE_FN_RET)
        ret->fn_type.ret = analyzeFnRetType(child);
    else
        ret->fn_type.ret = NULL;

    return ret;
}

Type* analyzeTypeName(Node* node) {
    expectNode(node, NODE_TYPE_TYPE_NAME);

    Vector name = getIdentifier(getNode(node, 0)); //std::vector<const char*>

    return getType(name);
}

Type* analyzeType(Node* node) {
    expectNode(node, NODE_TYPE_TYPE);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_REFERENCE)
        return analyzeReference(child);
    else if (child->type == NODE_TYPE_POINTER)
        return analyzePointer(child);
    else if (child->type == NODE_TYPE_BUFFER_TYPE)
        return analyzeBufferType(child);
    else if (child->type == NODE_TYPE_STRUCT_TYPE)
        return analyzeStructType(child);
    else if (child->type == NODE_TYPE_PACKED_TYPE)
        return analyzePackedType(child);
    else if (child->type == NODE_TYPE_UNION_TYPE)
        return analyzeUnionType(child);
    else if (child->type == NODE_TYPE_TUPLE)
        return analyzeTuple(child);
    else if (child->type == NODE_TYPE_FN_TYPE)
        return analyzeFnType(child);
    else if (child->type == NODE_TYPE_TYPE_NAME)
        return analyzeTypeName(child);
    else
        unexpectedNode(node);
}

Type* anlyzeOptionalType(Node* node) {
    expectNode(node, NODE_TYPE_OPTIONAL_TYPE);

    Node* child = getNode(node, 0);

    if (child->type == -1)
        return NULL;
    else if (child->type == NODE_TYPE_TYPE)
        return analyzeType(child);
    else
        unexpectedNode(child);
}

Operand* analyzeVarDecl(Node* node) {
    expectNode(node, NODE_TYPE_VAR_DECL);

    Operand* ret = malloc(sizeof(Instruction));
    ret->kind = OPERAND_KIND_VAR_DECL;

    ret->var_decl.name = getIdentifier(getNode(node, 0));
    ret->var_decl.type = anlyzeOptionalType(getNode(node, 1));
    ret->var_decl.init = analyzeExpression(getNode(node, 2));

    if (ret->var_decl.type) {
        if (!compare(ret->var_decl.init->type, ret->var_decl.type))
            incompatibleTypes(ret->var_decl.init->type, ret->var_decl.type);
    }
    else
        ret->var_decl.type = ret->var_decl.init->type;

    addVariable(ret->var_decl.name, ret->var_decl.init);

    return ret;
}

void analyzeTypedef(Node* node) {
    expectNode(node, NODE_TYPE_TYPEDEF);

    Type* type  = analyzeType(getNode(node, 2));
    Vector name = getIdentifier(getNode(node, 1)); //std::vector<const char*>

    addType(name, type);
}

void analyzeUsing(Node* node) {
    expectNode(node, NODE_TYPE_USING);

    bool nmsp = false;
    if (getNode(node, 0))
        nmsp = true;

    usize i = 0;
    while (i < node->size) {
        Vector name = getIdentifier(getNode(node, i));

        if (nmsp)
            vectorPushBack(using_namespaces, name);
        else
            vectorPushBack(using_names, name);

        i++;
    }
}

Operand* analyzeParenScope(Node* node) {
    expectNode(node, NODE_TYPE_PAREN_SCOPE);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_PAREN_SCOPE;
    ret->scope.instructions = vectorNew();
    ret->scope.returns = NULL;

    usize i = 0;
    while (i < node->size) {
        Node* child = getNode(node, 0);

        if (child->type == NODE_TYPE_DECL_INSTR)
            vectorPushBack(ret->scope.instructions, analyzeDeclInstr(child));

        else if (child->type == NODE_TYPE_EXEC_INSTR) {
            Operand* op = analyzeExecInstr(child);
            Instruction* instr = malloc(sizeof(Instruction));
            instr->kind = INSTRUCTION_KIND_OPERAND;
            instr->operand = *op;
            free(op);
            ret->scope.returns = &instr->operand;

            vectorPushBack(ret->scope.instructions, instr);
        }

        else
            unexpectedNode(child);

        i++;
    }

    if (!ret->scope.returns) {
        ret->scope.returns = malloc(sizeof(Operand));
        voidValue(ret->scope.returns);
    }

    return ret;
}

Operand* analyzeBraceScope(Node* node) {
    expectNode(node, NODE_TYPE_BRACE_SCOPE);

    Operand* ret = malloc(sizeof(Operand));
    ret->kind = OPERAND_KIND_BRACE_SCOPE;
    ret->scope.instructions = vectorNew();
    ret->scope.returns = NULL;

    usize i = 0;
    while (i < node->size) {
        Node* child = getNode(node, 0);

        if (child->type == NODE_TYPE_DECL_INSTR)
            vectorPushBack(ret->scope.instructions, analyzeDeclInstr(child));

        else if (child->type == NODE_TYPE_EXEC_INSTR) {
            Operand* op = analyzeExecInstr(child);
            Instruction* instr = malloc(sizeof(Instruction));
            instr->kind = INSTRUCTION_KIND_OPERAND;
            instr->operand = *op;
            free(op);
            ret->scope.returns = &instr->operand;

            vectorPushBack(ret->scope.instructions, instr);
        }

        else
            unexpectedNode(child);

        i++;
    }

    if (!ret->scope.returns) {
        ret->scope.returns = malloc(sizeof(Operand));
        voidValue(ret->scope.returns);
    }

    return ret;
}

Operand* analyzeNamespace(Node* node) {
    expectNode(node, NODE_TYPE_NAMESPACE);

    Vector nmsp = getIdentifier(getNode(node, 0));
    usize size = vectorSize(namespaces);
    vectorAppend(namespaces, nmsp);

    Operand* ret = analyzeBraceScope(getNode(node, 1));

    vectorResize(namespaces, size);

    return ret;
}

Operand* analyzeExecInstr(Node* node) {
    expectNode(node, NODE_TYPE_EXEC_INSTR);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_VAR_DECL)
        return analyzeVarDecl(child);
    else if (child->type == NODE_TYPE_IF)
        return analyzeIf(child);
    else if (child->type == NODE_TYPE_NAMESPACE)
        return analyzeNamespace(child);
    else if (child->type == NODE_TYPE_PAREN_SCOPE)
        return analyzeParenScope(child);
    else if (child->type == NODE_TYPE_BRACE_SCOPE)
        return analyzeBraceScope(child);
    else
        unexpectedNode(child);
}

Instruction* analyzeDeclInstr(Node* node) {
    expectNode(node, NODE_TYPE_DECL_INSTR);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_USING) {
        analyzeUsing(child);
        return NULL;
    }
    else if (child->type == NODE_TYPE_FUNCTION)
        return analyzeFunction(child);
    else if (child->type == NODE_TYPE_COROUTINE)
        return analyzeCoroutine(child);
    else if (child->type == NODE_TYPE_TYPEDEF) {
        analyzeTypedef(child);
        return NULL;
    }
    else if (child->type == NODE_TYPE_WHILE)
        return analyzeWhile(child);
    else
        unexpectedNode(child);
}

Instruction* analyzeNode(Node* node) {
    expectNode(node, NODE_TYPE_NODE);

    Node* child = getNode(node, 0);

    if (child->type == NODE_TYPE_DECL_INSTR)
        return analyzeDeclInstr(child);

    else if (child->type == NODE_TYPE_EXEC_INSTR) {
        Operand* op = analyzeExecInstr(child);
        Instruction* instr = malloc(sizeof(Instruction));
        instr->kind = INSTRUCTION_KIND_OPERAND;
        instr->operand = *op;
        free(op);

        return instr;
    }

    else
        unexpectedNode(child);
}

//std::vector<Instruction*>
Vector analyzeProgram(Node* node) {
    expectNode(node, NODE_TYPE_PROGRAM);

    Vector instrs = vectorNew(); //std::vector<Instruction*>

    usize i = 0;
    while (i < node->size) {
        Instruction* instr = analyzeNode(getNode(node, i));
        if (instr)
            vectorPushBack(instrs, instr);
        i++;
    }

    return instrs;
}

//std::vector<Instruction*>
Vector analyze(Node* node) {
    types = vectorNew();
    variables = vectorNew();

    newContext();

    usize i = 0;
    while (i < 21) {
        Vector name = vectorNew(); //std::vector<const char*>
        vectorPushBack(name, (void*)primitives[i].name);
        addType(name, &primitives[i].type);
        i++;
    }

    return analyzeProgram(node);
}