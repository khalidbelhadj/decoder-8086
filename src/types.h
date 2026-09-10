#ifndef TYPES_H
#define TYPES_H

#include "base.h"
#include "strings.h"

#define USAGES                  \
    USAGE(BITS_LITERAL)         \
    USAGE(BITS_MOD)             \
    USAGE(BITS_REG)             \
    USAGE(BITS_RM)              \
    USAGE(BITS_SR)              \
    USAGE(BITS_DISP)            \
    USAGE(BITS_DATA)            \
    USAGE(BITS_HAS_DISP)        \
    USAGE(BITS_DISP_ALWAYS_W)   \
    USAGE(BITS_HAS_DATA)        \
    USAGE(BITS_W_MAKES_DATA_W)  \
    USAGE(BITS_RM_REG_ALWAYS_W) \
    USAGE(BITS_REL_JMP_DISP)    \
    USAGE(BITS_D)               \
    USAGE(BITS_S)               \
    USAGE(BITS_W)               \
    USAGE(BITS_V)               \
    USAGE(BITS_Z)               \
    USAGE(BITS_COUNT)

typedef enum : u8 {
#define USAGE(name) name,
    USAGES
#undef USAGE
} Usage;

extern const String usage_names[BITS_COUNT + 1];

typedef struct {
    Usage usage;
    u8 bit_count;
    u8 value;
} InstructionBits;

#define REGISTERS              \
    REGISTER(AL, "al", 0b0000) \
    REGISTER(CL, "cl", 0b0001) \
    REGISTER(DL, "dl", 0b0010) \
    REGISTER(BL, "bl", 0b0011) \
    REGISTER(AH, "ah", 0b0100) \
    REGISTER(CH, "ch", 0b0101) \
    REGISTER(DH, "dh", 0b0110) \
    REGISTER(BH, "bh", 0b0111) \
    REGISTER(AX, "ax", 0b1000) \
    REGISTER(CX, "cx", 0b1001) \
    REGISTER(DX, "dx", 0b1010) \
    REGISTER(BX, "bx", 0b1011) \
    REGISTER(SP, "sp", 0b1100) \
    REGISTER(BP, "bp", 0b1101) \
    REGISTER(SI, "si", 0b1110) \
    REGISTER(DI, "di", 0b1111)

/*
  Represents a register where the most significant bit is W
*/
typedef enum : u8 {
#define REGISTER(r, rname, value) r = value,
    REGISTERS
#undef REGISTER
} Register;

extern const String register_names[1 << 4];

#define B(bits)                                                \
    (InstructionBits) {                                        \
        .usage = BITS_LITERAL, .bit_count = sizeof(#bits) - 1, \
        .value = 0b##bits                                      \
    }
#define D {.usage = BITS_D, .bit_count = 1}
#define S {.usage = BITS_S, .bit_count = 1}
#define W {.usage = BITS_W, .bit_count = 1}
#define V {.usage = BITS_V, .bit_count = 1}
#define Z {.usage = BITS_Z, .bit_count = 1}
#define XXX {.usage = BITS_DATA, .bit_count = 3, .value = 0}
#define YYY {.usage = BITS_DATA, .bit_count = 3, .value = 3}
#define RM {.usage = BITS_RM, .bit_count = 3}
#define MOD {.usage = BITS_MOD, .bit_count = 2}
#define REG {.usage = BITS_REG, .bit_count = 3}
#define SR {.usage = BITS_SR, .bit_count = 2}
#define ADDR                                              \
    {.usage = BITS_HAS_DISP, .bit_count = 0, .value = 1}, \
        {.usage = BITS_DISP_ALWAYS_W, .bit_count = 0, .value = 1}

#define DATA {.usage = BITS_HAS_DATA, .bit_count = 0, .value = 1}
#define DATA_IF_W {.usage = BITS_W_MAKES_DATA_W, .bit_count = 0, .value = 1}

#define IMP_D(_value) {.usage = BITS_D, .bit_count = 0, .value = _value}
#define IMP_W(_value) {.usage = BITS_W, .bit_count = 0, .value = _value}
#define IMP_REG(_value) {.usage = BITS_REG, .bit_count = 0, .value = _value}
#define IMP_MOD(_value) {.usage = BITS_MOD, .bit_count = 0, .value = _value}
#define IMP_RM(_value) {.usage = BITS_RM, .bit_count = 0, .value = _value}

#define INSTRUCTIONS                                                          \
    INST(MOV, {B(100010), D, W, MOD, REG, RM})                                \
    INSTALT(MOV, {B(1100011), W, MOD, B(000), RM, DATA, DATA_IF_W, IMP_D(0)}) \
    INSTALT(MOV, {B(1011), W, REG, DATA, DATA_IF_W, IMP_D(1)})                \
    INSTALT(MOV, {B(1010000), W, ADDR, IMP_REG(0), IMP_MOD(0), IMP_D(1),      \
                  IMP_RM(0b110)})                                             \
    INSTALT(MOV, {B(1010001), W, ADDR, IMP_REG(0), IMP_MOD(0), IMP_D(0),      \
                  IMP_RM(0b110)})                                             \
                                                                              \
    INST(ADD, {B(000000), D, W, MOD, REG, RM})                                \
    INSTALT(ADD, {B(1000001), W, MOD, B(000), RM, DATA, DATA_IF_W, IMP_D(0)})

typedef enum : u8 {
    OPERATION_NONE,

#define INST(mnemonic, ...) OPERATION_##mnemonic,
#define INSTALT(...)
    INSTRUCTIONS

        OPERATION_COUNT,
#undef INST
#undef INSTALT
} Operation;

typedef struct {
    Operation op;
    // We don't need more than 16 bit patterns
    InstructionBits bits[16];
} InstructionFormat;

extern const String operation_names[OPERATION_COUNT];
extern const InstructionFormat formats[];
extern const usize formats_len;

// Bit pattern of rm
typedef struct {
    enum {
        EA_BX_SI = 0b000,
        EA_BX_DI = 0b001,
        EA_BP_SI = 0b010,
        EA_BP_DI = 0b011,
        EA_SI = 0b100,
        EA_DI = 0b101,
        EA_BP = 0b110,
        EA_BX = 0b111,
        EA_DIRECT_ADDRESS = 0b1000
    } sum;
    i16 disp;
    bool is_wide;
} EffectiveAddress;

typedef enum {
    OPERAND_EMPTY,
    OPERAND_REGISTER,
    OPERAND_EFFECTIVE_ADDRESS,
    OPERAND_IMMEDIATE,
} OperandType;

typedef struct {
    OperandType type;
    union {
        Register reg;
        EffectiveAddress ea;
        u16 imm;
    } as;
} Operand;

typedef struct {
    Operation op;
    u8 size;
    Operand operands[2];
    bool is_wide;
} Instruction;

#endif  // TYPES_H
