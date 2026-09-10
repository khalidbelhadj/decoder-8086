#include "decode.h"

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

static u16 parse_value(ByteArray bytes, usize offset, bool is_wide, bool *ok) {
    u16 value = 0;

    if (is_wide) {
        u8 d0 = byte_array_read_safe(bytes, offset, ok);
        if (!*ok) {
            whereami;
            return 0;
        }
        u8 d1 = byte_array_read_safe(bytes, offset + 1, ok);
        if (!*ok) {
            whereami;
            return 0;
        }
        value = (d1 << 8) | d0;
    } else {
        value = byte_array_read_safe(bytes, offset, ok);
        if (!*ok) {
            whereami;
            return 0;
        }
    }

    return value;
}

static Instruction decode_instruction_from_format(const ByteArray bytes,
                                                  usize offset,
                                                  InstructionFormat format) {
    log_debug("");
    log_debug("trying to decode %.*s at offset %u: 0x%x",
              string_fmt(operation_names[format.op]), offset,
              byte_array_read(bytes, offset));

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
                bool ok = true;
                current_byte = byte_array_read_safe(bytes, offset, &ok);
                if (!ok) {
                    log_error("Ran out of bytes when trying to parse %.*s",
                              string_fmt(usage_names[current_bits.usage]));
                    whereami;
                    return (Instruction){0};
                }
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
                log_debug(
                    "expected in literal 0x%x, found 0x%x, bits_remaining=%u",
                    current_bits.value, read_bits, bits_remaining);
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

    log_debug("mod = %u", mod);
    log_debug("w = %u", w);
    log_debug("rm = %u", rm);
    log_debug("d = %u", d);
    log_debug("has_data = %u", has_data);
    log_debug("data_is_w = %u", data_is_w);
    log_debug("has_disp = %u", has_disp);
    log_debug("disp_is_w = %u", disp_is_w);

    bool ok = true;
    if (has_disp) {
        bits[BITS_DISP] |= parse_value(bytes, offset, disp_is_w, &ok);
        if (!ok) {
            log_error("Ran out of bytes when trying to parse disp");
            whereami;
            return (Instruction){0};
        }
        offset += disp_is_w ? 2 : 1;
    }

    if (has_data) {
        bits[BITS_DATA] |= parse_value(bytes, offset, data_is_w, &ok);
        if (!ok) {
            log_debug(
                "Ran out of bytes when trying to parse data: "
                "starting_offset=%u, offset=%u",
                starting_offset, offset);
            whereami;
            return (Instruction){0};
        }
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
                .sum = has_direct_address ? EA_DIRECT_ADDRESS : rm,
                .is_wide = disp_is_w,
                .disp = bits[BITS_DISP]};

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
    log_debug("offset %u", offset);
    for (usize i = 0; i < formats_len; ++i) {
        InstructionFormat format = formats[i];
        log_debug("decoding instruction i=%u, op=%.*s, offset=%u", i,
                  string_fmt(operation_names[format.op]), offset);
        Instruction instruction =
            decode_instruction_from_format(bytes, offset, format);
        if (instruction.op != OPERATION_NONE) {
            return instruction;
        }
    }

    whereami;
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

static String print_instruction(Arena *arena, Instruction instruction) {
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

    String result = operation_name;
    result = string_concat(arena, result, string_lit(" "));
    result = string_concat(arena, result, first_operand_string);
    result = string_concat(arena, result, string_lit(", "));
    result = string_concat(arena, result, second_operand_string);
    return result;
}

String decode(Arena *arena, char *file_path, bool *ok) {
    ByteArray bytes = read_entire_file(arena, file_path);


    String result = string_lit("bits 16\n");
    usize offset = 0;
    while (offset < bytes.size) {
        Instruction instruction = decode_instruction(bytes, offset);

        if (instruction.op == OPERATION_NONE) {
            whereami;
            log_error("Invalid instruction at offset %zu\n", offset);
            log_error("Result so far:\n%.*s", string_fmt(result));
            *ok = false;
           return (String){};
        }

        result = string_concat(arena, result, string_lit("\n"));
        result = string_concat(arena, result, print_instruction(arena, instruction));
        offset += instruction.size;
    }

    return result;
}
