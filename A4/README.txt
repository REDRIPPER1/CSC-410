CSC 410 Assignment 4 - MPI

This folder contains sequential and MPI versions of three programs:

1. Matrix multiplication
   Sequential: matrixMul/mainM.c
   MPI:        matrixMul/mpiMatrixMul.c

2. Sieve of Eratosthenes
   Sequential: prime.c
   MPI:        prime_mpi.c

3. Trapezoidal-rule numerical integration
   Sequential: numIntegrate.c
   MPI:        numIntegrate_mpi.c

REQUIREMENTS

- A C compiler such as gcc
- An MPI installation that provides mpicc and mpiexec
- The math library (used when compiling the prime programs)

BUILD

Open a terminal in this folder and compile the programs:

  cc -O2 -Wall -Wextra -DN=1000 matrixMul/mainM.c -o matrix-seq
  mpicc -O2 -Wall -Wextra -DN=1000 matrixMul/mpiMatrixMul.c -o matrix-mpi

  cc -O2 -Wall -Wextra -DPRIME_LIMIT=10000000 prime.c -lm -o prime-seq
  mpicc -O2 -Wall -Wextra -DPRIME_LIMIT=10000000 prime_mpi.c -lm -o prime-mpi

  cc -O2 -Wall -Wextra -DN=1000000000 numIntegrate.c -o integrate-seq
  mpicc -O2 -Wall -Wextra -DN=1000000000 numIntegrate_mpi.c -o integrate-mpi

RUN AND RECORD TIMINGS

Run each sequential program once:

  ./matrix-seq
  ./prime-seq --quiet
  ./integrate-seq

Run each MPI program with 1, 2, 4, and 6 processes:

  mpiexec -n 1 ./matrix-mpi
  mpiexec -n 2 ./matrix-mpi
  mpiexec -n 4 ./matrix-mpi
  mpiexec -n 6 ./matrix-mpi

  mpiexec -n 1 ./prime-mpi --quiet
  mpiexec -n 2 ./prime-mpi --quiet
  mpiexec -n 4 ./prime-mpi --quiet
  mpiexec -n 6 ./prime-mpi --quiet

  mpiexec -n 1 ./integrate-mpi
  mpiexec -n 2 ./integrate-mpi
  mpiexec -n 4 ./integrate-mpi
  mpiexec -n 6 ./integrate-mpi

Each program prints an elapsed time. MPI timings use MPI_Wtime().
Record the elapsed time for each run in the assignment's Task 4 table.
The --quiet option for the prime programs suppresses the long list of
individual primes while still displaying the count and timing.

The benchmark workloads above are a 1000 by 1000 matrix, primes up to
10,000,000, and 1,000,000,000 integration intervals.
