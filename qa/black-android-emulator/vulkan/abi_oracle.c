/* A deliberately tiny role-dependent arithmetic oracle, not game code. */
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#if defined(__aarch64__)
#define COMPILED_ARCH "aarch64"
#elif defined(__x86_64__)
#define COMPILED_ARCH "x86_64"
#else
#error Unexpected architecture
#endif

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    uint32_t seed;
    if (!strcmp(argv[1], "host")) seed = UINT32_C(0x12345678);
    else if (!strcmp(argv[1], "guest")) seed = UINT32_C(0x87654321);
    else return 2;
    volatile uint32_t state = seed;
    for (unsigned i = 0; i < 4096; ++i) {
        uint32_t x = state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state = x;
    }
    printf("{\"role\":\"%s\",\"compiledArch\":\"%s\",\"pointerBytes\":%zu,"
           "\"iterations\":4096,\"checksum\":%" PRIu32 "}\n",
           argv[1], COMPILED_ARCH, sizeof(void *), (uint32_t)state);
    return 0;
}
