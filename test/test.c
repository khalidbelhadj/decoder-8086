#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string.h>
#include "base.h"
#include "log.h"

#define EXIT_ON_FAIL 0
#define LOG_FILE "test.log"

void test(const char *file_path) {
    log_message(LOG_INFO, "Running test for %s", file_path);

    char command[1 << 8];
    usize size = sizeof(command) / sizeof(char);
    int result;

    snprintf(command, size, "nasm %s.asm >> " LOG_FILE, file_path);
    result = system(command);
    if (result != 0) {
        log_message(LOG_ERROR, "Nasm failed");
        goto done;
    }

    memset(command, 0, sizeof(command));
    snprintf(command, size, "./build/main %s > %s_result.asm", file_path,
             file_path);
    result = system(command);
    if (result != 0) {
        log_message(LOG_ERROR, "Decoder failed");
        goto done;
    }

    memset(command, 0, sizeof(command));
    snprintf(command, size, "nasm %s_result.asm", file_path);
    result = system(command);
    if (result != 0) {
        log_message(LOG_ERROR, "Nasm failed on output");
        goto done;
    }

    memset(command, 0, sizeof(command));
    snprintf(command, size, "diff %s %s_result", file_path, file_path);
    result = system(command);
    if (result != 0) {
        goto done;
    }

done:
#if EXIT_ON_FAIL
    exit(EXIT_FAILURE);
#endif
    if (result == 0) {
        log_message(LOG_SUCCESS, "Passed %s");
    } else {
        log_message(LOG_ERROR, "Failed %s");
    }

    printf("\n");
}

int main(void) {
    test("files/listing_0037_single_register_mov");
    test("files/listing_0038_many_register_mov");
    test("files/listing_0039_more_movs");
    test("files/listing_0040_challenge_movs");
    test("files/listing_0041_add_sub_cmp_jnz");
    test("files/listing_0042_completionist_decode");
    return 0;
}
