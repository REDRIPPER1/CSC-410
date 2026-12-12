#include "matrixMul.h"
#include <mpi.h>

int main(int argc, char **argv)
{
    int rank, process_count;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &process_count);

    int *counts = malloc((size_t)process_count * sizeof(int));
    int *displacements = malloc((size_t)process_count * sizeof(int));
    if (counts == NULL || displacements == NULL) {
        fprintf(stderr, "Process %d: unable to allocate row distribution data.\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    int base_rows = N / process_count;
    int extra_rows = N % process_count;
    int row_start = 0;
    for (int process = 0; process < process_count; process++) {
        int rows = base_rows + (process < extra_rows);
        counts[process] = rows * N;
        displacements[process] = row_start * N;
        row_start += rows;
    }

    int local_rows = base_rows + (rank < extra_rows);
    int local_elements = local_rows * N;
    int *A = NULL;
    int *B = malloc((size_t)N * N * sizeof(int));
    int *C = NULL;
    int *local_A = local_elements > 0 ? malloc((size_t)local_elements * sizeof(int)) : NULL;
    int *local_C = local_elements > 0 ? malloc((size_t)local_elements * sizeof(int)) : NULL;
    if (rank == 0) {
        A = malloc((size_t)N * N * sizeof(int));
        C = malloc((size_t)N * N * sizeof(int));
    }

    if (B == NULL || (local_elements > 0 && (local_A == NULL || local_C == NULL)) ||
        (rank == 0 && (A == NULL || C == NULL))) {
        fprintf(stderr, "Process %d: unable to allocate matrix data.\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    if (rank == 0) {
        for (int i = 0; i < N * N; i++) {
            A[i] = 1;
            B[i] = 1;
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();
    MPI_Scatterv(A, counts, displacements, MPI_INT,
                 local_A, local_elements, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(B, N * N, MPI_INT, 0, MPI_COMM_WORLD);

    for (int i = 0; i < local_rows; i++) {
        for (int j = 0; j < N; j++) {
            int sum = 0;
            for (int k = 0; k < N; k++) {
                sum += local_A[i * N + k] * B[k * N + j];
            }
            local_C[i * N + j] = sum;
        }
    }

    MPI_Gatherv(local_C, local_elements, MPI_INT,
                C, counts, displacements, MPI_INT, 0, MPI_COMM_WORLD);
    double elapsed = MPI_Wtime() - start;

    if (rank == 0) {
        int valid = 1;
        for (int i = 0; i < N * N; i++) {
            if (C[i] != N) {
                valid = 0;
                break;
            }
        }
        printf("Matrix multiplication complete!\n");
        printf("Verification: %s (C[0] = %d)\n", valid ? "PASS" : "FAIL", C[0]);
        printf("Elapsed time: %.6f seconds\n", elapsed);
    }

    free(A);
    free(B);
    free(C);
    free(local_A);
    free(local_C);
    free(counts);
    free(displacements);
    MPI_Finalize();
    return 0;
}
