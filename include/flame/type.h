#ifndef FLAME_TYPE_H
#define FLAME_TYPE_H

enum TypeKind {
    TYPE_KIND_PRIMITIVE = 0
};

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
    PT_FLOAT_MAX = fsize,
};

typedef struct Type {
    enum  TypeKind kind;
    union {
        enum PrimitiveType primitive;
    };
} Type;

void initPrimitiveTypes();

#endif /*FLAME_TYPE_H*/