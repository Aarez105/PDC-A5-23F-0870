# PDC Assignment 4 --- Programming Using the Message-Passing Paradigm

**Student: Aarez Ahmed**
**Roll Number:23F-0870 **
**GitHub Repository:** `https://github.com/Aarez105/PDC-A5-23F-0870`

------------------------------------------------------------------------

## 1. Project Overview

This repository contains the solutions for PDC Assignment 4. The
assignment covers point-to-point communication, collective
communication, and parallel performance analysis.

The implementation is divided into three questions:

-   **Q1 --- Point-to-point communication:** chain communication, ring
    communication, and all-to-all communication using MPI.
-   **Q2 --- Collective communication:** scatter/reduce,
    broadcast/gather, and matrix-vector multiplication using MPI
    collective operations.
-   **Q3 --- Parallel Performance Analyzer:** serial and parallel
    implementations of summing integers from 1 through `n`, performance
    metrics, CSV output, and automated plots.

Q3 uses Python multiprocessing. This is one of the parallel approaches
explicitly permitted in the assignment.

## 2. Repository Structure

``` text
PDC-A4-[RollNo]/
├── mpi/
│   ├── q1a_chain.c
│   ├── q1b_ring.c
│   ├── q1c_alltoall.c
│   ├── q2a_scatter_reduce.c
│   ├── q2b_prime_counter.c
│   └── q2c_matvec.c
├── src/
│   ├── main.py
│   ├── metrics.py
│   └── plot.py
├── results/
│   ├── raw_timings.csv
│   └── metrics.csv
├── figures/
│   ├── execution_time_vs_p.png
│   ├── speedup_vs_p.png
│   ├── efficiency_vs_p.png
│   ├── overhead_vs_p.png
│   └── performance_dashboard.png
├── README.md
└── requirements.txt
```

## 3. Environment and Dependencies

The programs were tested on:

-   **Operating system:** Ubuntu running under WSL 2 on Windows 11
-   **Computer:** HP Pavilion Gaming Laptop 15
-   **RAM:** 24 GB
-   **GPU:** NVIDIA GeForce GTX 1650 (not used by these CPU-based
    programs)
-   **MPI implementation:** Open MPI
-   **C compiler:** GCC 15.2.0
-   **Python:** Python 3
-   **Python plotting library:** Matplotlib

The exact CPU model and Python version should be added from the machine
used for the final submission if required.

Install the C/MPI toolchain and Matplotlib on Ubuntu:

``` bash
sudo apt update
sudo apt install build-essential openmpi-bin libopenmpi-dev python3-matplotlib -y
```

Verify MPI:

``` bash
mpicc --version
mpirun --version
```

## 4. Build and Run Q1 --- Point-to-Point Communication

Run the following commands from the repository root.

### Q1A --- Chain Communication

``` bash
cd mpi
mpicc q1a_chain.c -o q1a_chain
mpirun --oversubscribe -np 4 ./q1a_chain
```

The four processes pass the value through the chain, producing the
required progression `42 → 84 → 94`.

### Q1B --- Ring Communication

Compile:

``` bash
mpicc q1b_ring.c -o q1b_ring
```

Blocking communication:

``` bash
mpirun --oversubscribe -np 4 ./q1b_ring blocking
mpirun --oversubscribe -np 6 ./q1b_ring blocking
```

Non-blocking communication:

``` bash
mpirun --oversubscribe -np 4 ./q1b_ring nonblocking
mpirun --oversubscribe -np 6 ./q1b_ring nonblocking
```

The ring sends each process's rank to its next neighbor and receives the
previous neighbor's rank. The blocking version uses an even/odd
send/receive ordering to avoid circular waiting. The non-blocking
version posts `MPI_Irecv` and `MPI_Isend`, then completes both
operations with `MPI_Waitall`.

### Q1C --- All-to-All Communication

``` bash
mpicc q1c_alltoall.c -o q1c_alltoall
mpirun --oversubscribe -np 3 ./q1c_alltoall
```

The program verifies the received values using:

``` text
recv_buf[i] == i * 10 + rank
```

## 5. Build and Run Q2 --- Collective Communication

### Q2A --- Scatter and Reduce

``` bash
mpicc q2a_scatter_reduce.c -o q2a_scatter_reduce
mpirun --oversubscribe -np 1 ./q2a_scatter_reduce
mpirun --oversubscribe -np 2 ./q2a_scatter_reduce
mpirun --oversubscribe -np 4 ./q2a_scatter_reduce
```

The program distributes one million values with `MPI_Scatter`,
calculates local partial sums, and combines them with `MPI_Reduce`. The
expected sum is:

\[ `\frac{1,000,000(1,000,001)}{2}`{=tex} = 500000500000 \]

### Q2B --- Broadcast and Gather Prime Counter

``` bash
mpicc q2b_prime_counter.c -o q2b_prime_counter
mpirun --oversubscribe -np 4 ./q2b_prime_counter 2 100000
```

The range boundaries are broadcast to the processes. Each process counts
primes in its assigned portion, and `MPI_Gather` collects the local
counts. The expected total number of primes in the inclusive range 2
through 100,000 is **9,592**.

### Q2C --- Matrix-Vector Multiplication

``` bash
mpicc q2c_matvec.c -o q2c_matvec
mpirun --oversubscribe -np 2 ./q2c_matvec
mpirun --oversubscribe -np 4 ./q2c_matvec
```

The matrix is defined by `A[i][j] = i + j`, and the vector by
`x[i] = i + 1`. The program broadcasts the vector, scatters matrix rows,
performs local multiplication, and gathers the output vector. The
expected result is:

``` text
204, 240, 276, 312, 348, 384, 420, 456
```

## 6. Run Q3 --- Parallel Performance Analyzer

Q3 uses **Option 1: Sum of `n` numbers**, calculating the sum of
integers from 1 through `n`.

The serial implementation is used as the `p = 1` baseline. For parallel
runs, Python's `multiprocessing.Pool` distributes contiguous ranges
among workers. Each run checks its result against the expected
mathematical sum.

Run a short smoke test:

``` bash
PDC_QUICK=1 python3 src/main.py
```

Run the full assignment experiment:

``` bash
PDC_QUICK=0 python3 src/main.py
```

The full experiment uses:

-   Problem sizes: `1,000,000`, `10,000,000`, and `100,000,000`
-   Worker counts: `1`, `2`, `4`, and `8`
-   Repetitions: `5` for each `(n, p)` combination
-   Total measurements: `3 × 4 × 5 = 60`

The program writes raw measurements to `results/raw_timings.csv`,
computes metrics into `results/metrics.csv`, prints a metrics table, and
generates plots in `figures/`.

## 7. Performance Metrics

For each problem size and process count, the metrics module uses the
median measured execution time.

  Metric                          Formula
  ------------------------------- ------------------------------------
  Speedup                         (S = T_S / T_P)
  Efficiency                      (E = S / p)
  Cost                            (C = p `\times `{=tex}T_P)
  Total overhead                  (T_o = p `\times `{=tex}T_P - T_S)
  Serial fraction (Karp--Flatt)   (f = (1/S - 1/p) / (1 - 1/p))

Here, `T_S` is the serial execution time, `T_P` is the parallel
execution time, and `p` is the number of workers. For `p = 1`, the
serial fraction is reported as zero because the Karp--Flatt expression
is undefined at one process.

## 8. Measured Results

The following table reports the median execution times from the full
benchmark run on the machine described above.

  --------------------------------------------------------------------------
    Problem size   1 worker (s)  2 workers (s)  4 workers (s)  8 workers (s)
           (`n`)                                              
  -------------- -------------- -------------- -------------- --------------
       1,000,000       0.037894       0.179537       0.072731       0.099635

      10,000,000       0.194011       0.165129       0.140719       0.128953

     100,000,000       1.707129       0.892981       0.576845       0.458414
  --------------------------------------------------------------------------

Selected metrics for `n = 100,000,000`:

    Workers   Speedup   Efficiency   Cost (s)   Overhead (s)
  --------- --------- ------------ ---------- --------------
          1     1.000        1.000     1.7071         0.0000
          2     1.912        0.956     1.7860         0.0788
          4     2.959        0.740     2.3074         0.6003
          8     3.724        0.465     3.6673         1.9602

All 60 benchmark runs completed and reported `PASS`, meaning that each
computed sum matched the expected result.

## 9. Performance Analysis

The measurements show that parallel performance depends strongly on the
problem size. For one million numbers, the serial implementation is
faster than all tested parallel configurations. The two-worker median is
approximately 0.1795 seconds, compared with 0.0379 seconds for one
worker. The four- and eight-worker runs are also slower than the serial
baseline. For this relatively small workload, the cost of starting
worker processes, distributing ranges, and collecting partial results
outweighs the benefit of parallel computation.

For ten million numbers, parallel execution begins to improve the
measured time. The eight-worker run takes approximately 0.1290 seconds,
compared with 0.1940 seconds serially, giving a speedup of about 1.505.
However, efficiency decreases as the worker count increases because
speedup does not grow proportionally with the number of workers.

The clearest improvement occurs with one hundred million numbers. The
serial median is approximately 1.7071 seconds. The two-, four-, and
eight-worker medians are approximately 0.8930, 0.5768, and 0.4584
seconds, respectively. The eight-worker configuration achieves the best
measured execution time and a speedup of approximately 3.724. Its
efficiency is approximately 0.465, showing that the speedup is not
linear. Total overhead also increases with worker count, reaching
approximately 1.9602 seconds at eight workers.

These results illustrate the effect of parallel overhead and workload
size. A larger problem provides more computation to distribute, making
the cost of multiprocessing more worthwhile. For smaller problems,
process-management overhead can dominate. The measurements also show
that using more workers does not guarantee better efficiency. The best
configuration depends on the amount of work and the overhead introduced
by parallel execution.

## 10. Generated Visualizations

The plotting script generates the following figures automatically:

1.  `figures/execution_time_vs_p.png` --- execution time versus process
    count, with one line per problem size.
2.  `figures/speedup_vs_p.png` --- speedup versus process count,
    including an ideal linear speedup reference.
3.  `figures/efficiency_vs_p.png` --- parallel efficiency versus process
    count.
4.  `figures/overhead_vs_p.png` --- total overhead versus process count.
5.  `figures/performance_dashboard.png` --- a single dashboard
    containing all four plots.

Each plot includes a title, labelled axes, units where applicable, and a
legend.

## 11. Notes

-   The reported times are measurements from one machine and can vary
    with system load, background processes, and runtime conditions.
-   The `PDC_QUICK=1` mode is intended only for a smoke test. Its
    results should not replace the full assignment measurements.
-   The optional bonus problem-size estimate for maintaining efficiency
    as the worker count doubles was not implemented.
-   Replace the repository URL, roll number, and any machine details
    that need correction before submission.
