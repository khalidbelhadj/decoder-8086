#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string.h>
#include "base.h"
#include "log.h"
#include "decode.h"

#define EXIT_ON_FAIL 0
#define LOG_FILE "test.log"
#define INPUT_FOLDER "files/"
#define OUTPUT_FOLDER "test/output/"

void test_file(const char *file_name) {
    char asm_file_path[1 << 8] = {0};
    usize asm_file_path_size = sizeof(asm_file_path) / sizeof(char);
    snprintf(asm_file_path, asm_file_path_size, INPUT_FOLDER"%s.asm", file_name);
    printf("asm_file_path = %s\n", asm_file_path);

    char input_file_path[1 << 8] = {0};
    usize input_file_path_size = sizeof(input_file_path) / sizeof(char);
    snprintf(input_file_path, input_file_path_size, OUTPUT_FOLDER"%s", file_name);
    printf("input_file_path = %s\n", input_file_path);

    char output_asm_file_path[1 << 8] = {0};
    usize output_asm_file_path_size = sizeof(output_asm_file_path) / sizeof(char);
    snprintf(output_asm_file_path, output_asm_file_path_size, OUTPUT_FOLDER"%s_output.asm", file_name);
    printf("output_asm_file_path = %s\n", output_asm_file_path);

    char output_file_path[1 << 8] = {0};
    usize output_file_path_size = sizeof(output_file_path) / sizeof(char);
    snprintf(output_file_path, output_file_path_size, OUTPUT_FOLDER"%s_output", file_name);
    printf("output_file_path = %s\n", output_file_path);

    char command[1 << 8];
    usize size = sizeof(command) / sizeof(char);
    int result;

    snprintf(command, size, "nasm %s -o %s >> " LOG_FILE, asm_file_path, input_file_path);
    result = system(command);
    if (result != 0) {
        log_error("Nasm failed");
        goto test_file_done;
    }

    snprintf(command, size, "./build/main %s >> %s ", input_file_path, output_asm_file_path);
    Arena arena = arena_create(MiB(1));
    bool ok = true;
    String decoded = decode(&arena, input_file_path, &ok);
    FILE *file = fopen(output_asm_file_path, "w");
    if (file == NULL) {
        log_error("Failed to open file %s", output_asm_file_path);
        goto test_file_done;
    }
    string_dump_to_file(decoded, file);

    if (!ok) {
        log_error("Decoder failed");
        goto test_file_done;
    }

    snprintf(command, size, "nasm %s -o %s", output_asm_file_path, output_file_path);
    result = system(command);
    if (result != 0) {
        log_error("Nasm failed on decoded output");
        goto test_file_done;
    }

test_file_done:
    #if EXIT_ON_FAIL
        exit(EXIT_FAILURE);
    #endif
        if (result == 0 && ok) {
            log_success("Passed %s");
        } else {
            log_error("Failed %s");
        }

        printf("\n");
}


int main(void) {
    // log_disable_level(LOG_DEBUG);
    // test_file("listing_0037_single_register_mov");
    // test_file("listing_0038_many_register_mov");
    // test_file("listing_0039_more_movs");
    // test_file("listing_0040_challenge_movs");
    test_file("listing_0041_add_sub_cmp_jnz");
    // test_file("listing_0042_completionist_decode");
    return 0;
}
