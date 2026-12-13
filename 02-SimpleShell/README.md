# SimpleShell

SimpleShell is a lightweight Unix-like command interpreter written in C for Linux. It demonstrates process creation, command execution, pipes, signal handling and resource tracking using Unix system calls.

## How it works

1. The shell displays a prompt and reads a command from standard input.
2. It parses the command and its arguments, separating pipeline stages when necessary.
3. It creates child processes using `fork()` and executes programs using `execvp()`.
4. For pipelines, `pipe()` and `dup2()` connect the output of one process to the input of the next.
5. The shell waits for its children using `wait4()` and records execution statistics.
6. The `history` command displays previously entered commands. Pressing Ctrl+C or reaching end-of-input prints detailed session history and exits.

## Project structure

```text
02-SimpleShell/
├── simple-shell.c
├── fib.c
├── helloworld.c
├── file.txt
├── Makefile
└── README.md
```

## Prerequisites

- Linux
- GCC
- GNU Make

On Ubuntu/Debian:

```bash
sudo apt update
sudo apt install build-essential
```

## Build and run

From the `02-SimpleShell` directory:

```bash
make
make run
```

Alternatively, after building:

```bash
./simple-shell
```

The shell displays the following prompt:

```text
custom_shell:~$
```

Enter commands without the prompt prefix. For example:

```bash
ls
ls /home
echo Hello World
wc -l fib.c
grep printf helloworld.c
./fib 40
./helloworld
uniq file.txt
cat fib.c | wc -l
cat helloworld.c | grep print | wc -l
history
```

The Fibonacci test returns `102334155`, and the Hello World test prints `Hello World!`.

Press Ctrl+C to terminate the shell and display the session report. Ctrl+D at an empty prompt also exits. The report includes the command, child PIDs, start and end timestamps, elapsed wall-clock time, peak child resident memory (KB on Linux), and exit status. For pipelines, memory is the largest reported peak RSS among the direct children, and exit status follows the last pipeline stage. Failed and rejected commands are retained in history; built-in commands and rejected input have no child PID.

To remove generated executables:

```bash
make clean
```

## Limitations

- Commands and arguments are separated by whitespace; quotes and backslashes are not supported.
- Supports pipelines but not file redirection, shell expansion, background execution or job control.
- `history` is the only implemented built-in. Commands requiring changes to the shell itself, such as `cd` and `export`, are not supported.
- History is stored only for the current session.
- Ctrl+C exits the shell rather than returning to the prompt; active direct children are terminated and reaped. Full descendant process management is not implemented.

## Contributors

Developed as part of the CSE 231 Operating Systems course.

- [Satyajeet Singh](https://github.com/satyajeet-byte)
- [Sumit Kumar](https://github.com/Sumit4022)

The original assignment implementation is subject to course restrictions on public distribution.
