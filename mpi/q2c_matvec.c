#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define M 8

int main(int argc, char **argv) {
    int rank, p, rc;
    int *A = NULL, x[M], local_A[M * M], local_y[M];
    int y[M], serial_y[M];
    rc = MPI_Init(&argc, &argv); /* Initialize MPI. */
    if (rc != MPI_SUCCESS) return EXIT_FAILURE;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank); /* Get rank. */
    MPI_Comm_size(MPI_COMM_WORLD, &p); /* Get process count. */

    if (M % p != 0) {
        if (rank == 0) fprintf(stderr, "M=8 must be divisible by process count\n");
        MPI_Finalize(); /* Finalize MPI when process count is unsupported. */
        return EXIT_FAILURE;
    }
    if (rank == 0) {
        A = (int *)malloc(M * M * sizeof(int));
        if (!A) MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE); /* Abort if root matrix allocation fails. */
        for (int i = 0; i < M; ++i) {
            x[i] = i + 1;
            for (int j = 0; j < M; ++j) A[i * M + j] = i + j;
        }
    }
    MPI_Bcast(x, M, MPI_INT, 0, MPI_COMM_WORLD); /* Broadcast the complete input vector to every process. */
    MPI_Scatter(A, (M / p) * M, MPI_INT, local_A, (M / p) * M, MPI_INT, 0, MPI_COMM_WORLD); /* Scatter equal contiguous row blocks. */

    for (int i = 0; i < M / p; ++i) {
        local_y[i] = 0;
        for (int j = 0; j < M; ++j) local_y[i] += local_A[i * M + j] * x[j];
    }
    MPI_Gather(local_y, M / p, MPI_INT, y, M / p, MPI_INT, 0, MPI_COMM_WORLD); /* Gather each process's output rows into y. */

    if (rank == 0) {
        for (int i = 0; i < M; ++i) {
            serial_y[i] = 0;
            for (int j = 0; j < M; ++j) serial_y[i] += A[i * M + j] * x[j];
        }
        printf("Parallel y = [");
        for (int i = 0; i < M; ++i) printf("%s%d", i ? ", " : "", y[i]);
        printf("]\\n");
        int ok = 1;
        for (int i = 0; i < M; ++i) {
            if (y[i] != serial_y[i]) ok = 0;
        }
        printf("Serial verification: %s\\n", ok ? "PASS" : "FAIL");
        free(A);
    }
    MPI_Finalize(); /* Finalize MPI. */
    return EXIT_SUCCESS;
}
