#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <time.h>

#ifndef PRIME_LIMIT
#define PRIME_LIMIT 10000000
#endif

static double wallTime(void)
{
    struct timespec now;
    timespec_get(&now, TIME_UTC);
    return now.tv_sec + now.tv_nsec / 1000000000.0;
}

int main(int argc, char **argv)
{
    int n = PRIME_LIMIT;
    bool quiet = false;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--quiet") == 0) {
            quiet = true;
        }
    }

    bool *isPrime = (bool *)malloc((size_t)(n + 1) * sizeof(bool));
    if (isPrime == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        return 1;
    }

    double startTime = wallTime();
    for (int i = 0; i <= n; ++i) {
        isPrime[i] = true;
    }
    isPrime[0] = false;
    if (n >= 1) {
        isPrime[1] = false;
    }

    int limit = (int)sqrt((double)n);
    for (int p = 2; p <= limit; ++p) {
        if (isPrime[p]) {
            for (int i = p * p; i <= n; i += p) {
                isPrime[i] = false;
            }
        }
    }

    int primeCount = 0;
    if (!quiet) {
        printf("Prime numbers up to %d:\n", n);
    }
    for (int i = 2; i <= n; ++i) {
        if (isPrime[i]) {
            ++primeCount;
            if (!quiet) {
                printf("%d ", i);
            }
        }
    }
    double elapsed = wallTime() - startTime;

    if (!quiet) {
        printf("\n");
    }
    printf("Prime count: %d\n", primeCount);
    printf("Elapsed time: %.6f seconds\n", elapsed);

    free(isPrime);
    return 0;
}
