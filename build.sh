set -ex

gcc -std=c11 -g -Wall -Wextra src/main.c src/util.c src/strings.c src/arena.c src/types.c src/log.c src/decode.c -o build/main
gcc -std=c11 -g -Wall -Wextra -Isrc test/test.c src/util.c src/strings.c src/arena.c src/types.c src/log.c src/decode.c -o build/test
