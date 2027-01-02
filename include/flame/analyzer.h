#ifndef FLAME_ANALYZER_H
#define FLAME_ANALYZER_H

#include "flame/lexer.h"
#include "flame/utils.h"

//Forward declarations
typedef struct Type Type;
typedef struct Expression Expression;
typedef struct Instruction Instruction;
typedef struct Operand Operand;

enum PrimitiveType {
    PT_i1 = 0,
    PT_i8,
    PT_i16,
    PT_i32,
    PT_i64,
    PT_i128,
    PT_ssize,
    PT_u1,
    PT_u8,
    PT_u16,
    PT_u32,
    PT_u64,
    PT_u128,
    PT_usize,
    PT_f16,
    PT_bf16,
    PT_f32,
    PT_f64,
    PT_f128,
    PT_fsize,
    PT_void,
    PT_MAX,
    PT_SIGNED_MIN = PT_i1,
    PT_SIGNED_MAX = PT_ssize,
    PT_UNSIGNED_MIN = PT_u1,
    PT_UNSIGNED_MAX = PT_usize,
    PT_FLOAT_MIN = PT_f16,
    PT_FLOAT_MAX = PT_fsize,
};

enum Operation {
    OPERATION_ADD,
    OPERATION_ADD_EQUALS,
    OPERATION_SUB_EQUALS,
    OPERATION_SHL_EQUALS,
    OPERATION_SHR_EQUALS,
    OPERATION_AND_EQUALS,
    OPERATION_OR_EQUALS,
    OPERATION_XOR_EQUALS,
    OPERATION_MUL_EQUALS,
    OPERATION_DIV_EQUALS,
    OPERATION_MOD_EQUALS,
    OPERATION_MOV,
    OPERATION_LOR,
    OPERATION_LAND,
    OPERATION_OR,
    OPERATION_XOR,
    OPERATION_AND,
    OPERATION_NOT_EQUALS,
    OPERATION_EQUALS,
    OPERATION_LESS,
    OPERATION_GREATER,
    OPERATION_ELESS,
    OPERATION_EGREATER,
    OPERATION_SUB,
    OPERATION_SHL,
    OPERATION_SHR,
    OPERATION_MUL,
    OPERATION_DIV,
    OPERATION_MOD,

    OPERATION_VALUE
};

typedef struct Context {
    UnorderedMap types; //std::unordered_map<char*, Type*>
} Context;

enum OperandKind {
    OPERAND_KIND_VAR_DECL,
    OPERAND_KIND_IF,
    OPERAND_KIND_EXPRESSION,
    OPERAND_KIND_VOID_VALUE,
    OPERAND_KIND_STRING,
    OPERAND_KIND_NUMBER,
    OPERAND_KIND_VARIABLE,
    OPERAND_KIND_LOGIC,

    OPERAND_KIND_PRE_DEC,
    OPERAND_KIND_PRE_INC,
    OPERAND_KIND_ADDRESS,
    OPERAND_KIND_DEREFERENCE,
    OPERAND_KIND_ELEMENT,
    OPERAND_KIND_FIELD,
    OPERAND_KIND_CALL,

    OPERAND_KIND_FUNCTION,
    OPERAND_KIND_PAREN_SCOPE,
    OPERAND_KIND_BRACE_SCOPE
};

typedef struct VarDecl {
    Vector name; //std::vector<const char*>
    Type* type;
    Operand* init;
} VarDecl;

typedef struct If {
    Operand* condition;
    Operand* if_true;
    Operand* if_false;
} If;

typedef struct Call {
    Operand* operand;
    Vector args; //std::vector<Expression*>
} Call;

typedef struct Field {
    Operand* operand;
    Vector name; //std::vector<const char*>
} Field;

typedef struct Expression {
    Operand* op1;
    enum Operation operation;
    Operand* op2;

    Type* type;
} Expression;

typedef struct Function {
    Vector parameters;
    Type* returns;
    Operand* body;

    bool is_public, is_inline;
} Function;

typedef struct Scope {
    Operand* returns;
    Vector instructions; //std::vector<Instruction*>
} Scope;

typedef struct Operand {
    enum OperandKind kind;
    union {
        const char* string;
        const char* number;
        Vector variable; //std::vector<const char*>
        bool logic;

        VarDecl var_decl;
        If instr_if;
        Expression expr;
        Call call;
        Field field;
        Function* function;
        Scope scope;

        Operand* source_operand;
    };

    Type* type;
} Operand;

enum TypeKind {
    TYPE_KIND_PRIMITIVE,
    TYPE_KIND_REFERENCE,
    TYPE_KIND_POINTER,
    TYPE_KIND_STRUCT,
    TYPE_KIND_PACKED,
    TYPE_KIND_UNION,
    TYPE_KIND_BUFFER,
    TYPE_KIND_TUPLE,
    TYPE_KIND_FN_TYPE,
    TYPE_KIND_NONE
};

typedef struct BufferType {
    bool is_num;
    union {
        Operand* size;
        usize num_size;
    };
    Type* source_type;
} BufferType;

typedef struct StructType {
    UnorderedMap names;               //std::unordered_map<const char*, usize> - выдаст индекс
    Vector types;                     //std::vector<Type*>
    UnorderedMapUsize default_values; //std::unordered_map<usize, Expression*> - принимает индекс, выдаёт инициализацию
} StructType;

typedef struct UnionType {
    UnorderedMap names; //std::unordered_map<const char*, usize> - выдаст индекс
    Vector types;       //std::vector<Type*>
} UnionType;

typedef struct Parameter {
    Vector name; //std::vector<const char*>
    Type* type;
    Operand* default_val;
} Parameter;

typedef struct FnType {
    Vector parameters; //std::vector<Parameter*>
    Type*  ret;
} FnType;

typedef struct Type {
    enum TypeKind kind;
    union {
        enum PrimitiveType primitive;   // PRIMITIVE
        struct Type* source_type;       // POINTER_LIKE
        StructType struct_type;         // STRUCT
        BufferType buffer;              // BUFFER
        Vector tuple;                   // TUPLE     //std::vector<Type*>
        FnType fn_type;                 // FN_TYPE
        UnionType union_type;
    };
} Type;

typedef struct While {
    Operand* cond;
    Operand* while_true;
    Operand* if_false;
} While;

enum InstructionKind {
    INSTRUCTION_KIND_FUNCTION,
    INSTRUCTION_KIND_WHILE,
    INSTRUCTION_KIND_OPERAND
};

typedef struct Instruction {
    enum InstructionKind kind;
    union {
        Function function;
        While instr_while;
        Operand operand;
    };
} Instruction;

extern Token* current_token;

#endif /*FLAME_ANALYZER_H*/