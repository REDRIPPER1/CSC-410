CSC 410 A2_4: Pthreads

This assignment contains a pthread-based numerical integration program, three
parallel merge-sort approaches, and two parallel bubble-sort programs.

REQUIREMENTS

- GCC or another C compiler with POSIX pthread support
- Linux, WSL, or another POSIX-compatible system

TASK 1: NUMERICAL INTEGRATION

p_integrate.c approximates the integral of 4 / (1 + x * x) from 0 to 1 with
the trapezoidal rule. The default is 1,000,000,000 intervals and four threads.
Workers compute independent partial sums, which the main thread adds after
joining them.

Compile and run with the defaults:

  gcc -O2 -std=c11 -pthread p_integrate.c -o p_integrate
  ./p_integrate

The optional arguments are the interval count and either a thread count or
seq to run the sequential implementation:

  ./p_integrate 1000000000 4
  ./p_integrate 1000000000 seq

Thread counts must be between 1 and 64. A one-thread run still creates a
pthread; use seq for a true sequential run.

TASK 2: PARALLEL MERGE SORT

main_merge.c creates the same random input for the sequential sort and each
parallel approach, times them, and checks that their sorted results match.
The array size is SIZE in p_merge.h (100,000 elements by default).

Compile and run:

  gcc -O2 -std=c11 -pthread p_merge.c main_merge.c -o merge_sort
  ./merge_sort

The optional argument sets the thread count, from 1 to 64:

  ./merge_sort 4

The program reports the sequential timing and timings for all three approaches:

1. Segment-based: Sorts one segment per thread, then merges the sorted
   segments.
2. Recursive thread creation: Splits the sort recursively and limits the
   total number of created threads.
3. Thread pool: Reuses a fixed group of workers for segment-sorting and
   merging tasks.

TASK 4: BENCHMARKING

Build optimized executables before measuring:

  gcc -O2 -std=c11 -pthread p_integrate.c -o p_integrate
  gcc -O2 -std=c11 -pthread p_merge.c main_merge.c -o merge_sort
  gcc -O2 -pthread p_bubble_1.c -o bubble1
  gcc -O2 -pthread p_bubble_2.c -o bubble2

Run numerical integration with the required interval count and each thread
count. Run the sequential version separately. /usr/bin/time reports elapsed
wall-clock time:



  /usr/bin/time -f "Bubble_1 elapsed: %e seconds" ./bubble1 > /dev/null
  /usr/bin/time -f "Bubble_2 elapsed: %e seconds" ./bubble2 > /dev/null

