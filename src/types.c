#include "types.h"

const String usage_names[BITS_COUNT + 1] = {
#define USAGE(name) [name] = string_lit(#name),
    USAGES
#undef USAGE
};

const String register_names[1 << 4] = {
#define REGISTER(r, rname, value) [value] = string_lit(rname),
    REGISTERS
#undef REGISTER
};

const InstructionFormat formats[] = {
#define INST(mnemonic, encoding, ...) \
    {OPERATION_##mnemonic, encoding, __VA_ARGS__},
#define INSTALT INST
    INSTRUCTIONS
#undef INST
#undef INSTALT
};
const usize formats_len = sizeof(formats) / sizeof(formats[0]);

const String operation_names[OPERATION_COUNT] = {string_lit("none"),
#define INST(mnemonic, ...) string_lit(#mnemonic),
#define INSTALT(...)
                                                 INSTRUCTIONS
#undef INST
#undef INSTALT
};
