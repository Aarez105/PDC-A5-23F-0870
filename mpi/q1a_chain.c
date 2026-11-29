#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    int rank, size, x = 0, rc;
    const int tag = 100;

    rc = MPI_Init(&argc, &argv); /* Initialize the MPI environment. */
    if (rc != MPI_SUCCESS) return EXIT_FAILURE;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank); /* Obtain this process's rank. */
    MPI_Comm_size(MPI_COMM_WORLD, &size); /* Obtain the total process count. */

    if (size != 4) {
        if (rank == 0) fprintf(stderr, "Run exactly 4 processes: mpirun -np 4 ./q1a_chain\n");
        MPI_Finalize(); /* Shut down MPI before exiting. */
        return EXIT_FAILURE;
    }

    if (rank == 0) {
        x = 42;
        MPI_Send(&x, 1, MPI_INT, 1, tag, MPI_COMM_WORLD); /* Send initial value to process 1. */
        printf("P0: sent %d to P1\n", x);
    } else if (rank == 1) {
        MPI_Recv(&x, 1, MPI_INT, 0, tag, MPI_COMM_WORLD, MPI_STATUS_IGNORE); /* Receive from process 0. */
        printf("P1: received %d from P0\n", x);
        x *= 2;
        MPI_Send(&x, 1, MPI_INT, 2, tag, MPI_COMM_WORLD); /* Forward doubled value to process 2. */
        printf("P1: sent %d to P2\n", x);
    } else if (rank == 2) {
        MPI_Recv(&x, 1, MPI_INT, 1, tag, MPI_COMM_WORLD, MPI_STATUS_IGNORE); /* Receive from process 1. */
        printf("P2: received %d from P1\n", x);
        x += 10;
        MPI_Send(&x, 1, MPI_INT, 3, tag, MPI_COMM_WORLD); /* Forward updated value to process 3. */
        printf("P2: sent %d to P3\n", x);
    } else {
        MPI_Recv(&x, 1, MPI_INT, 2, tag, MPI_COMM_WORLD, MPI_STATUS_IGNORE); /* Receive final value from process 2. */
        printf("P3: received %d from P2; final value = %d\n", x, x);
    }

    MPI_Finalize(); /* Release MPI resources. */
    return EXIT_SUCCESS;
}
