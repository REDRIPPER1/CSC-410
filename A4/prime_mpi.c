#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <mpi.h>

#ifndef PRIME_LIMIT
#define PRIME_LIMIT 10000000
#endif

int main(int argc, char **argv)
{
    int rank, processCount;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &processCount);

    int n = PRIME_LIMIT;
    bool quiet = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--quiet") == 0) {
            quiet = true;
        }
    }

    int lowerBound = rank * n / processCount;
    int upperBound = (rank + 1) * n / processCount - 1;
    if (rank == processCount - 1) {
        upperBound = n;
    }
    if (upperBound < lowerBound) {
        upperBound = lowerBound - 1;
    }

    int localLength = upperBound >= lowerBound ? upperBound - lowerBound + 1 : 0;
    bool *localPrimes = localLength > 0
                            ? (bool *)malloc((size_t)localLength * sizeof(bool))
                            : NULL;
    if (localLength > 0 && localPrimes == NULL) {
        fprintf(stderr, "Process %d: memory allocation failed.\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }
    for (int i = 0; i < localLength; ++i) {
        localPrimes[i] = true;
    }
    if (rank == 0) {
        if (localLength > 0) {
            localPrimes[0] = false;
        }
        if (n >= 1 && lowerBound <= 1 && upperBound >= 1) {
            localPrimes[1 - lowerBound] = false;
        }
    }

    int limit = (int)sqrt((double)n);
    bool *basePrimes = (bool *)malloc((size_t)(limit + 1) * sizeof(bool));
    if (basePrimes == NULL) {
        fprintf(stderr, "Process %d: memory allocation failed.\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }
    for (int i = 0; i <= limit; ++i) {
        basePrimes[i] = true;
    }
    basePrimes[0] = false;
    if (n >= 1) {
        basePrimes[1] = false;
    }
    for (int p = 2; p <= limit; ++p) {
        if (basePrimes[p]) {
            for (int i = p * p; i <= limit; i += p) {
                basePrimes[i] = false;
            }
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double startTime = MPI_Wtime();
    for (int p = 2; p <= limit; ++p) {
        if (basePrimes[p]) {
            int firstMultiple = p * p;
            if (firstMultiple < lowerBound) {
                firstMultiple = lowerBound + ((p - (lowerBound % p)) % p);
            }
            for (int i = firstMultiple; i <= upperBound; i += p) {
                if (i >= lowerBound) {
                    localPrimes[i - lowerBound] = false;
                }
            }
        }
    }

    int localCount = 0;
    for (int i = 0; i < localLength; ++i) {
        int value = lowerBound + i;
        if (value >= 2 && localPrimes[i]) {
            ++localCount;
        }
    }
    int totalCount = 0;
    MPI_Reduce(&localCount, &totalCount, 1, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);
    double elapsed = MPI_Wtime() - startTime;

    if (rank == 0) {
        if (!quiet) {
            printf("Prime numbers up to %d:\n", n);
        }
        for (int process = 0; process < processCount; ++process) {
            int processLower = process * n / processCount;
            int processUpper = (process + 1) * n / processCount - 1;
            if (process == processCount - 1) {
                processUpper = n;
            }
            int length = processUpper >= processLower
                             ? processUpper - processLower + 1
                             : 0;

            bool *received = localPrimes;
            if (process != 0) {
                received = length > 0
                               ? (bool *)malloc((size_t)length * sizeof(bool))
                               : NULL;
                if (length > 0 && received == NULL) {
                    fprintf(stderr, "Root process: memory allocation failed.\n");
                    MPI_Abort(MPI_COMM_WORLD, 1);
                }
                if (length > 0) {
                    MPI_Recv(received, length, MPI_C_BOOL, process, 0,
                             MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                }
            }
            if (!quiet) {
                for (int i = 0; i < length; ++i) {
                    int value = processLower + i;
                    if (value >= 2 && received[i]) {
                        printf("%d ", value);
                    }
                }
            }
            if (process != 0) {
                free(received);
            }
        }
        if (!quiet) {
            printf("\n");
        }
        printf("Prime count: %d\n", totalCount);
        printf("Elapsed time: %.6f seconds\n", elapsed);
    } else if (localLength > 0) {
        MPI_Send(localPrimes, localLength, MPI_C_BOOL, 0, 0,
                 MPI_COMM_WORLD);
    }

    free(localPrimes);
    free(basePrimes);
    MPI_Finalize();
    return 0;
}
