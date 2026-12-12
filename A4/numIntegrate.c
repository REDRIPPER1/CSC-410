#include <stdio.h>
#include <time.h>

#ifndef N
#define N 100000 // intervals
#endif

static double wallTime(void)
{
    struct timespec now;
    timespec_get(&now, TIME_UTC);
    return now.tv_sec + now.tv_nsec / 1000000000.0;
}

double f(double x) {
    return 4.0 / (1.0 + x * x); // Function to integrate
}

double trapezoidalRule() 
{
    const double lowerBound = 0.0;
    const double upperBound = 1.0;
    const double intervalWidth = (upperBound - lowerBound) / N;
    double sum = (f(lowerBound) + f(upperBound)) / 2.0;

    for (int i = 1; i < N; ++i) {
        sum += f(lowerBound + i * intervalWidth);
    }

    return sum * intervalWidth;
}

int main() {
    double start = wallTime();
    double pi = trapezoidalRule();
    double elapsed = wallTime() - start;
    printf("Estimated value of π: %f\n", pi);
    printf("Elapsed time: %.6f seconds\n", elapsed);
    return 0;
}
