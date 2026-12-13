# SimpleScheduler

SimpleScheduler is a lightweight Round Robin process scheduler written in C for Linux. It extends the SimpleShell concept from Assignment-2 to demonstrate process control, inter-process communication, scheduling and time-quantum-based execution.

## How it works

1. SimpleShell starts a separate scheduler process and establishes a pipe for job submissions.
2. The user submits an executable using `submit ./executable`.
3. The scheduler creates the job using `fork()`. The child stops itself with `SIGSTOP` before calling `exec`.
4. At each time slice, the scheduler takes up to `NCPU` jobs from the front of the ready queue and resumes them using `SIGCONT`.
5. When the time slice expires, the scheduler stops unfinished jobs with `SIGSTOP`, collects completed jobs using `waitpid()`, and returns unfinished jobs to the rear of the queue.
6. Newly submitted jobs are admitted at scheduling boundaries. Scheduling starts automatically and the scheduler waits without busy polling when idle.
7. On shell termination, the submission pipe closes. The scheduler finishes all accepted jobs, prints the final report to the shell's terminal and exits.

Each job is created only once. Its PID and execution state are preserved across time slices.

## Project structure

```text
03-SimpleScheduler/
├── README.md
├── Makefile
├── simple-shell.c
├── simple-scheduler.c
├── scheduler.h
├── dummy_main.h
├── fib.c
├── Hello.c
└── job1.c
```

## Prerequisites

- Linux
- GCC with C11 support
- GNU Make

On Ubuntu/Debian:

```bash
sudo apt update
sudo apt install build-essential
```

## Build and run

From the `03-SimpleScheduler` directory:

```bash
make
./simpleshell 2 100
```

- `NCPU`: maximum number of jobs scheduled concurrently (here, 2).
- `TSLICE`: time quantum in milliseconds (here, 100).

Alternatively:

```bash
make run NCPU=2 TSLICE=100
```

Submit the included workloads at the shell prompt:

```text
SimpleShell$ submit ./hello
SimpleShell$ submit ./fib
SimpleShell$ submit ./job1
```

Scheduling begins automatically. You can submit more jobs while others are executing. The optional `schedule` command only confirms that scheduling is automatic; it is not required.

Press Ctrl+C, enter `exit`, or send EOF (Ctrl+D at an empty prompt) to stop accepting jobs. The shell waits for all submitted jobs to finish naturally before exiting. Job output may interleave with the prompt and other jobs' output.

### Scheduling report

The final report includes the executable name, PID, completion time, waiting time, number of scheduled slices and exit status. Times are measured in TSLICE units:

- Completion: elapsed scheduling quanta from admission to completion (turnaround time).
- Wait: quanta spent in the ready queue without running.
- Run: quanta in which the job was scheduled, including its final partial quantum.

A job that finishes within its first scheduled slice is charged one running slice. New submissions received during a running quantum are admitted at a boundary; partial-quantum submission latency is not included. Idle time between batches is not counted. Timing values depend on workloads and system load.

### Running another executable

Use a trusted, finite, CPU-bound program with no arguments or blocking input. For consistency with the original assignment, include `dummy_main.h` after `stdio.h` in its source:

```c
#include <stdio.h>
#include "dummy_main.h"

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    puts("Hello from a scheduled job");
    return 0;
}
```

Save it as `example.c` in the project directory, compile and submit it:

```bash
gcc -std=c11 example.c -o example
./simpleshell 1 50
```

```text
SimpleShell$ submit ./example
```

The supplied wrapper is preserved. The scheduler's pre-execution stop is implemented in the forked child before `exec`, so otherwise compatible executables do not strictly require the wrapper.

### Cleaning build files

```bash
make clean
```

## Limitations

- This is a user-space scheduling simulation, not a kernel scheduler. NCPU limits concurrent jobs; it does not pin them to specific physical CPU cores.
- Only simple executable paths without arguments, spaces or shell operators are accepted. Pipelines, redirection and general shell commands are not supported.
- Intended for trusted, finite, non-interactive jobs. Normal shutdown waits indefinitely for a job that never terminates; there is no artificial ten-slice cutoff.
- Scheduling controls direct child processes only, not arbitrary descendants or jobs that manage their own stop/continue signals.
- Timing is quantum-based, not exact CPU accounting. Signal delivery and scheduling overhead can introduce small deviations.
- Job capacity is dynamically allocated and limited by available OS resources. There is no persistence, priority scheduling or dynamic CPU/time-slice configuration.
- The Fibonacci workload uses unsigned arithmetic, so values beyond its representable range wrap around; it is intended as a CPU workload, not an arbitrary-precision calculator.

## Contributors

Developed as part of the CSE 231 Operating Systems course.

- [Satyajeet Singh](https://github.com/satyajeet-byte)
- [Sumit Kumar](https://github.com/Sumit4022)

The original assignment implementation is subject to course restrictions on public distribution.
