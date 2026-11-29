#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    int rank, p, i, j, rc;
    const int tag = 300;
    int *local_data, *recv_buf;

    rc = MPI_Init(&argc, &argv); /* Initialize MPI. */
    if (rc != MPI_SUCCESS) return EXIT_FAILURE;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank); /* Get this process's rank. */
    MPI_Comm_size(MPI_COMM_WORLD, &p); /* Get total process count. */

    local_data = (int *)malloc((size_t)p * sizeof(int));
    recv_buf = (int *)malloc((size_t)p * sizeof(int));
    if (!local_data || !recv_buf) {
        fprintf(stderr, "P%d: memory allocation failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE); /* Abort all ranks after allocation failure. */
    }
    for (i = 0; i < p; ++i) {
        local_data[i] = rank * 10 + i;
        recv_buf[i] = -1;
    }
    recv_buf[rank] = local_data[rank]; /* Own contribution is already local. */

    /* Deadlock-safe pairwise schedule. Every process visits pairs (i,j)
       in the same global order. For each pair i<j, rank i sends first while
       rank j receives first; then rank j sends and rank i receives. Other
       ranks wait at that pair's turn. This avoids a circular wait even if
       MPI_Send uses rendezvous rather than eager buffering. */
    for (int i = 0; i < p; ++i) {
        for (int dest = i + 1; dest < p; ++dest) {
            if (rank == i) {
                MPI_Send(&local_data[dest], 1, MPI_INT, dest, tag + i * p + dest,
                         MPI_COMM_WORLD); /* Send this rank's value for destination dest. */
                MPI_Recv(&recv_buf[dest], 1, MPI_INT, dest, tag + dest * p + i,
                         MPI_COMM_WORLD, MPI_STATUS_IGNORE); /* Receive dest's value for this rank. */
            } else if (rank == dest) {
                MPI_Recv(&recv_buf[i], 1, MPI_INT, i, tag + i * p + dest,
                         MPI_COMM_WORLD, MPI_STATUS_IGNORE); /* Receive rank i's value for this process. */
                MPI_Send(&local_data[i], 1, MPI_INT, i, tag + dest * p + i,
                         MPI_COMM_WORLD); /* Send this rank's value back to rank i. */
            }
        }
    }

    printf("P%d recv_buf = [", rank);
    for (j = 0; j < p; ++j) printf("%s%d", j ? ", " : "", recv_buf[j]);
    printf("]\n");

    free(local_data);
    free(recv_buf);
    MPI_Finalize(); /* Finalize MPI. */
    return EXIT_SUCCESS;
}
