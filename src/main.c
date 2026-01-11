#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>
#include "log.h"
#include "strings.h"
#include "types.h"
#include "arena.h"
#include "util.h"

static String ea_to_string(Arena *arena, EffectiveAddress ea) {
    String result = string_lit("");

    switch (ea.sum) {
        case EA_BX_SI:
            result = string_concat(arena, result, string_lit("bx + si"));
            break;
        case EA_BX_DI:
            result = string_concat(arena, result, string_lit("bx + di"));
            break;
        case EA_BP_SI:
            result = string_concat(arena, result, string_lit("bp + si"));
            break;
        case EA_BP_DI:
            result = string_concat(arena, result, string_lit("bp + di"));
            break;
        case EA_SI:
            result = string_concat(arena, result, string_lit("si"));
            break;
        case EA_DI:
            result = string_concat(arena, result, string_lit("di"));
            break;
        case EA_BP:
            result = string_concat(arena, result, string_lit("bp"));
            break;
        case EA_BX:
            result = string_concat(arena, result, string_lit("bx"));
            break;
        case EA_DIRECT_ADDRESS:
            break;
    }

    if (ea.disp != 0) {
        if (result.length != 0) {
            String sign = string_from_ctr(
                arena,
                (ea.is_wide ? (i16)ea.disp : (i8)ea.disp) > 0 ? " + " : " - ");
            result = string_concat(arena, result, sign);
        }

        String disp_string = ea.is_wide
                                 ? string_format(arena, "%d", abs((i16)ea.disp))
                                 : string_format(arena, "%d", abs((i8)ea.disp));
        result = string_concat(arena, result, disp_string);
    }

    result = string_concat(arena, string_lit("["), result);
    result = string_concat(arena, result, string_lit("]"));
    return result;
}

static u16 parse_value(ByteArray bytes, usize offset, bool is_wide) {
    u16 value = 0;

    if (is_wide) {
        u8 d0 = byte_array_read(bytes, offset);
        u8 d1 = byte_array_read(bytes, offset + 1);
        value = (d1 << 8) | d0;
    } else {
        value = byte_array_read(bytes, offset);
    }

    return value;
}

static Instruction decode_instruction_from_format(const ByteArray bytes,
                                                  usize offset,
                                                  InstructionFormat format) {
    usize starting_offset = offset;
    u16 bits[BITS_COUNT] = {0};
    u32 has_bits_mask = 0;

    u8 bits_remaining = 0;  // Number of bits remaining in the current byte
    byte current_byte = 0;  // Current byte being read
    for (usize i = 0; i < array_len(format.bits); ++i) {
        InstructionBits current_bits = format.bits[i];
        if (current_bits.usage == BITS_LITERAL && current_bits.bit_count == 0) {
            // We have reached an unset byte which indicated the end of the
            // instruction
            break;
        }

        u8 read_bits = current_bits.value;
        if (current_bits.bit_count != 0) {
            if (bits_remaining == 0) {
                current_byte = byte_array_read(bytes, offset);
                bits_remaining = 8;
                ++offset;
            }
            log_assert(bits_remaining >= current_bits.bit_count,
                       "not enough bits");
            bits_remaining -= current_bits.bit_count;
            read_bits = current_byte;
            read_bits >>= bits_remaining;
            read_bits &= ~((u8)0b11111111 << current_bits.bit_count);
        }

        if (current_bits.usage == BITS_LITERAL) {
            // Our literal bits don't much, this isn't the right instruction
            if (read_bits != current_bits.value) {
                return (Instruction){0};
            }
        } else {
            bits[current_bits.usage] = read_bits;
            has_bits_mask |= (1 << (usize)current_bits.usage);
        }
    }

    u8 mod = bits[BITS_MOD];
    u8 w = bits[BITS_W];
    u8 rm = bits[BITS_RM];
    u8 s = bits[BITS_S];
    u8 d = bits[BITS_D];

    bool has_direct_address =
        (mod == 0b00 && rm == 0b110);  // Special case of mod = 0b00

    bool has_data = bits[BITS_HAS_DATA];
    bool data_is_w = bits[BITS_W_MAKES_DATA_W] && !s && w;
    bool has_disp =
        bits[BITS_HAS_DISP] || mod == 0b10 || mod == 0b01 || has_direct_address;
    bool disp_is_w =
        bits[BITS_DISP_ALWAYS_W] || mod == 0b10 || has_direct_address;

    log_message(LOG_DEBUG, "mod = %u", mod);
    log_message(LOG_DEBUG, "w = %u", w);
    log_message(LOG_DEBUG, "rm = %u", rm);
    log_message(LOG_DEBUG, "d = %u", d);
    log_message(LOG_DEBUG, "has_data = %u", has_data);
    log_message(LOG_DEBUG, "data_is_w = %u", data_is_w);
    log_message(LOG_DEBUG, "has_disp = %u", has_disp);
    log_message(LOG_DEBUG, "disp_is_w = %u", disp_is_w);

    if (has_disp) {
        bits[BITS_DISP] |= parse_value(bytes, offset, disp_is_w);
        offset += disp_is_w ? 2 : 1;
    }

    if (has_data) {
        bits[BITS_DATA] |= parse_value(bytes, offset, data_is_w);
        offset += data_is_w ? 2 : 1;
    }

    log_assert(offset > starting_offset, "invalid instruction size");

    Instruction result = {.op = format.op,
                          .size = offset - starting_offset,
                          .operands = {0},
                          .is_wide = w};

    Operand *first_operand = &result.operands[d ? 0 : 1];
    Operand *second_operand = &result.operands[d ? 1 : 0];

    if (has_bits_mask & (1 << BITS_REG)) {
        *first_operand =
            (Operand){.type = OPERAND_REGISTER,
                      .as = {.reg = (Register)(bits[BITS_REG] | (w << 3))}};
    }

    if (has_bits_mask & (1 << BITS_MOD)) {
        if (mod == 0b11) {
            *second_operand =
                (Operand){.type = OPERAND_REGISTER,
                          .as = {.reg = (Register)(rm | (w << 3))}};
        } else {
            EffectiveAddress ea = {
                .sum = rm, .is_wide = disp_is_w, .disp = bits[BITS_DISP]};

            if (has_direct_address) {
                ea.sum = EA_DIRECT_ADDRESS;
            }

            *second_operand =
                (Operand){.type = OPERAND_EFFECTIVE_ADDRESS, .as = {.ea = ea}};
        }
    }

    Operand *unused_operand =
        first_operand->type == OPERAND_EMPTY ? first_operand : second_operand;

    if (has_data) {
        *unused_operand = (Operand){.type = OPERAND_IMMEDIATE,
                                    .as = {.imm = bits[BITS_DATA]}};
    }

    return result;
}

static Instruction decode_instruction(ByteArray bytes, usize offset) {
    for (usize i = 0; i < formats_len; ++i) {
        InstructionFormat format = formats[i];
        log_message(LOG_DEBUG, "decoding instruction i=%u, op=%s, offset=%u", i,
                    operation_names[format.op], offset);
        Instruction instruction =
            decode_instruction_from_format(bytes, offset, format);
        if (instruction.op != OPERATION_NONE) {
            return instruction;
        }
    }

    return (Instruction){0};
}

static String operand_to_string(Arena *arena, Operand operand) {
    switch (operand.type) {
        case OPERAND_EMPTY:
            unreachable;
        case OPERAND_REGISTER:
            return string_from_ctr(arena,
                                   (char *)register_names[operand.as.reg].str);
        case OPERAND_EFFECTIVE_ADDRESS:
            return ea_to_string(arena, operand.as.ea);
        case OPERAND_IMMEDIATE:
            return string_format(arena, "%d", (i16)operand.as.imm);
    }
}

static void print_instruction(Arena *arena, Instruction instruction) {
    String first_operand_string =
        operand_to_string(arena, instruction.operands[0]);
    String second_operand_string =
        operand_to_string(arena, instruction.operands[1]);

    // Prefix with size of literal if immediate to address
    if (instruction.operands[1].type == OPERAND_IMMEDIATE &&
        instruction.operands[0].type == OPERAND_EFFECTIVE_ADDRESS) {
        second_operand_string = string_concat(
            arena,
            instruction.is_wide ? string_lit("word ") : string_lit("byte "),
            second_operand_string);
    }

    String operation_name = operation_names[instruction.op];
    printf("%.*s %.*s, %.*s\n", (int)operation_name.length, operation_name.str,
           (int)first_operand_string.length, first_operand_string.str,
           (int)second_operand_string.length, second_operand_string.str);
}

int main(int argc, char **argv) {
    log_disable_level(LOG_DEBUG);

    Arena arena = arena_create(MiB(1));
    log_assert(argc == 2, "wrong number of args");

    char *file_path = argv[1];
    ByteArray bytes = read_entire_file(&arena, file_path);

    printf("bits 16\n");

    usize offset = 0;
    while (offset < bytes.size) {
        Instruction instruction = decode_instruction(bytes, offset);

        if (instruction.op == OPERATION_NONE) {
            log_message(LOG_ERROR, "Invalid instruction at offset %zu\n",
                        offset);
            return 1;
        }

        print_instruction(&arena, instruction);
        offset += instruction.size;
    }
    return 0;
}
