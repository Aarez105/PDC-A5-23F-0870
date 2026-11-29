#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define N 1000000

int main(int argc, char **argv) {
    int rank, p, i, rc;
    int *array = NULL, *chunk;
    long long local_sum = 0, global_sum = 0;
    const long long expected = (long long)N * (N + 1) / 2;
    double start, elapsed;

    rc = MPI_Init(&argc, &argv); /* Initialize MPI. */
    if (rc != MPI_SUCCESS) return EXIT_FAILURE;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank); /* Get rank. */
    MPI_Comm_size(MPI_COMM_WORLD, &p); /* Get process count. */

    if (N % p != 0) {
        if (rank == 0) fprintf(stderr, "N must be divisible by process count\n");
        MPI_Finalize(); /* Shut down MPI on invalid process count. */
        return EXIT_FAILURE;
    }

    chunk = (int *)malloc((size_t)(N / p) * sizeof(int));
    if (!chunk) MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE); /* Abort if local memory allocation fails. */
    if (rank == 0) {
        array = (int *)malloc((size_t)N * sizeof(int));
        if (!array) MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE); /* Abort if root allocation fails. */
        for (i = 0; i < N; ++i) array[i] = i + 1;
    }

    MPI_Barrier(MPI_COMM_WORLD); /* Synchronize ranks before timing. */
    start = MPI_Wtime(); /* Start timing the scatter-compute-reduce section. */
    MPI_Scatter(array, N / p, MPI_INT, chunk, N / p, MPI_INT, 0, MPI_COMM_WORLD); /* Distribute equal-sized chunks. */
    for (i = 0; i < N / p; ++i) local_sum += chunk[i];
    MPI_Reduce(&local_sum, &global_sum, 1, MPI_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD); /* Sum local totals at root. */
    elapsed = MPI_Wtime() - start; /* Stop timing the parallel section. */

    if (rank == 0) {
        printf("Processes: %d\nComputed sum: %lld\nExpected sum: %lld\nVerification: %s\nElapsed time: %.6f seconds\n",
               p, global_sum, expected, global_sum == expected ? "PASS" : "FAIL", elapsed);
    }
    free(chunk);
    if (rank == 0) free(array);
    MPI_Finalize(); /* Finalize MPI. */
    return EXIT_SUCCESS;
}
