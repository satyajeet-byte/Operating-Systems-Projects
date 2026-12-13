# SimpleMultithreader

SimpleMultithreader is a lightweight, header-only parallel loop execution framework written in C++11 for Linux. It uses POSIX threads (Pthreads) to execute single and nested loops in parallel, allowing programmers to express loop bodies as lambda functions without manually managing threads.

## How it works

1. The user calls `parallel_for()` with loop bounds, a lambda and the desired thread count.
2. Iterations are divided into contiguous chunks, distributing any remainder across the first chunks.
3. The framework creates `numThreads - 1` worker threads while the main thread executes its own chunk.
4. For nested loops, only the outer loop is partitioned; each assigned outer iteration executes the full inner loop.
5. All workers are joined before the function returns.
6. Total elapsed execution time is printed in seconds using `std::chrono::steady_clock`.

Each call creates a fresh set of workers. No thread pool or C++ threading API is used.

## Project structure

```text
05-SimpleMultithreader/
├── simple-multithreader.h
├── vector.cpp
├── matrix.cpp
├── Makefile
└── README.md
```

## Prerequisites

- Linux with POSIX thread support
- G++ with C++11 support
- GNU Make

On Ubuntu/Debian:

```bash
sudo apt update
sudo apt install build-essential
```

## Build and run

From the `05-SimpleMultithreader` directory:

```bash
make
```

### Vector addition

```bash
./vector 4 1000000
```

### Matrix multiplication

```bash
./matrix 4 128
```

The first argument is the total number of threads, including the main thread. The second is the vector length or square matrix dimension. Use a positive thread count and a nonnegative problem size.

Alternatively, run `make run-vector` or `make run-matrix`.

Both programs verify their results using assertions and print `Test Success` when successful. The matrix example invokes the framework three times (allocation/initialization, multiplication and cleanup), so it prints three execution times. Actual timings vary by machine and workload.

## Using the API

Include `simple-multithreader.h` in a single-source C++ program with an `int main(int argc, char **argv)` entry point. The header retains the assignment's wrapper that invokes `user_main`.

### Single loop

```cpp
parallel_for(0, size, [&](int i) {
    C[i] = A[i] + B[i];
}, 4);
```

### Nested loop

```cpp
parallel_for(0, rows, 0, cols, [&](int i, int j) {
    C[i][j] = A[i][j] + B[i][j];
}, 4);
```

Bounds are half-open: the lower bound is included and the upper bound is excluded. Compile a custom single-source program with:

```bash
g++ -O3 -std=c++11 -pthread program.cpp -o program
```

If compiling a source file outside this directory, use `-iquote /path/to/05-SimpleMultithreader` rather than `-I` to avoid the generated `vector` executable shadowing the standard `<vector>` header.

## Cleaning build files

```bash
make clean
```

## Limitations

- Static chunking only; no dynamic load balancing or thread pool.
- The inner loop is not partitioned independently.
- The caller must ensure shared data and lambda operations are thread-safe.
- Excessive thread counts may cause overhead or resource exhaustion. Workers with empty chunks are still created to honor the requested count.
- Invalid loop bounds or thread counts raise an exception. Exceptions from loop bodies are rethrown after joining; other chunks may already have executed. Pthread creation or join failures terminate the program.
- Designed for single-source executables and ordinary non-nested calls. Concurrent or recursive invocations may create additional threads.
- The original test programs use simple command-line parsing; malformed or excessively large problem sizes are not comprehensively validated.

## Contributors

Developed as part of the CSE 231 Operating Systems course.

- [Satyajeet Singh](https://github.com/satyajeet-byte)
- [Sumit Kumar](https://github.com/Sumit4022)

The original assignment implementation is subject to course restrictions on public distribution.

