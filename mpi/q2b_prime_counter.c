#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

static int is_prime(int n) {
    if (n < 2) return 0;
    if (n == 2) return 1;
    if (n % 2 == 0) return 0;
    for (int d = 3; d <= n / d; d += 2) if (n % d == 0) return 0;
    return 1;
}

int main(int argc, char **argv) {
    int rank, p, bounds[2] = {2, 100000}, rc;
    int *counts = NULL, local_count = 0, a, b;
    rc = MPI_Init(&argc, &argv); /* Initialize MPI. */
    if (rc != MPI_SUCCESS) return EXIT_FAILURE;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank); /* Get rank. */
    MPI_Comm_size(MPI_COMM_WORLD, &p); /* Get process count. */

    if (rank == 0) {
        if (argc != 3) {
            fprintf(stderr, "Usage: mpirun -np 4 ./q2b_prime_counter <a> <b>\n");
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE); /* Stop all ranks if root arguments are missing. */
        }
        bounds[0] = atoi(argv[1]);
        bounds[1] = atoi(argv[2]);
        if (bounds[0] > bounds[1]) MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE); /* Reject invalid range. */
    }
    MPI_Bcast(bounds, 2, MPI_INT, 0, MPI_COMM_WORLD); /* Broadcast both range endpoints in one call. */
    a = bounds[0]; b = bounds[1];

    long long length = (long long)b - a + 1;
    long long chunk = (length + p - 1) / p;
    long long first = (long long)a + rank * chunk;
    long long last = first + chunk - 1;
    if (last > b) last = b;
    for (long long n = first; n <= last; ++n) if (is_prime((int)n)) ++local_count;

    if (rank == 0) {
        counts = (int *)malloc((size_t)p * sizeof(int));
        if (!counts) MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE); /* Abort if root cannot allocate gathered counts. */
    }
    MPI_Gather(&local_count, 1, MPI_INT, counts, 1, MPI_INT, 0, MPI_COMM_WORLD); /* Gather each rank's local prime count. */

    if (rank == 0) {
        int total = 0;
        for (int r = 0; r < p; ++r) {
            printf("Process %d local prime count: %d\n", r, counts[r]);
            total += counts[r];
        }
        printf("Total primes between %d and %d: %d\n", a, b, total);
        free(counts);
    }
    MPI_Finalize(); /* Finalize MPI. */
    return EXIT_SUCCESS;
}
