#include <mpi.h>
#include <stdio.h>

#ifndef N
#define N 100000
#endif

static double f(double x)
{
    return 4.0 / (1.0 + x * x);
}

int main(int argc, char **argv)
{
    int rank, process_count;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &process_count);

    const double lower_bound = 0.0;
    const double upper_bound = 1.0;
    const double interval_width = (upper_bound - lower_bound) / N;
    const long long interior_points = N - 1LL;
    const long long local_count = interior_points / process_count +
                                  (rank < interior_points % process_count);
    const long long first_index = 1 + rank * (interior_points / process_count) +
                                  (rank < interior_points % process_count
                                       ? rank
                                       : interior_points % process_count);

    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();
    double local_sum = 0.0;
    for (long long offset = 0; offset < local_count; offset++) {
        long long i = first_index + offset;
        local_sum += f(lower_bound + i * interval_width);
    }

    double sum = 0.0;
    MPI_Reduce(&local_sum, &sum, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        sum += (f(lower_bound) + f(upper_bound)) / 2.0;
        double pi = sum * interval_width;
        double elapsed = MPI_Wtime() - start;
        printf("Estimated value of pi: %.12f\n", pi);
        printf("Elapsed time: %.6f seconds\n", elapsed);
    }

    MPI_Finalize();
    return 0;
}
