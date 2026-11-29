#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Usage: mpirun -np 4 ./q1b_ring blocking
          mpirun -np 4 ./q1b_ring nonblocking */

int main(int argc, char **argv) {
    int rank, p, next, prev, sent, received = -1;
    int rc, use_nonblocking = 0;
    const int tag = 200;

    rc = MPI_Init(&argc, &argv); /* Initialize MPI. */
    if (rc != MPI_SUCCESS) return EXIT_FAILURE;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank); /* Get process rank. */
    MPI_Comm_size(MPI_COMM_WORLD, &p); /* Get number of processes. */

    if (argc > 1 && strcmp(argv[1], "nonblocking") == 0) use_nonblocking = 1;
    next = (rank + 1) % p;
    prev = (rank - 1 + p) % p;
    sent = rank;

    if (!use_nonblocking) {
        /* Even ranks send first; odd ranks receive first. This breaks the
           circular wait and is safe for both eager and rendezvous messages. */
        if (rank % 2 == 0) {
            MPI_Send(&sent, 1, MPI_INT, next, tag, MPI_COMM_WORLD); /* Send own rank to next process. */
            MPI_Recv(&received, 1, MPI_INT, prev, tag, MPI_COMM_WORLD, MPI_STATUS_IGNORE); /* Receive from previous process. */
        } else {
            MPI_Recv(&received, 1, MPI_INT, prev, tag, MPI_COMM_WORLD, MPI_STATUS_IGNORE); /* Receive first to avoid deadlock. */
            MPI_Send(&sent, 1, MPI_INT, next, tag, MPI_COMM_WORLD); /* Send own rank after receive. */
        }
    } else {
        MPI_Request req[2];
        MPI_Irecv(&received, 1, MPI_INT, prev, tag, MPI_COMM_WORLD, &req[0]); /* Post receive before sending. */
        MPI_Isend(&sent, 1, MPI_INT, next, tag, MPI_COMM_WORLD, &req[1]); /* Start nonblocking send to next process. */
        MPI_Waitall(2, req, MPI_STATUSES_IGNORE); /* Complete both outstanding operations. */
    }

    printf("Process %d: sent %d to P%d, received %d from P%d (%s)\n",
           rank, sent, next, received, prev,
           use_nonblocking ? "nonblocking" : "blocking");
    MPI_Finalize(); /* Finalize MPI. */
    return EXIT_SUCCESS;
}
