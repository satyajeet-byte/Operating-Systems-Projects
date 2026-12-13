# SimpleLoader

SimpleLoader is a lightweight ELF executable loader written in C for Linux. It demonstrates how executable code can be loaded into memory and executed using ELF headers, memory mapping and function pointers.

## How it works

1. The launcher validates the input ELF file and checks its compatibility.
2. The loader reads the ELF header and program header table.
3. It locates the `PT_LOAD` segment containing the entry point.
4. It allocates memory using `mmap()` and copies the segment contents into memory.
5. It sets memory permissions using `mprotect()`.
6. It calculates the relocated entry point, calls `_start()` and prints its return value.
7. It releases allocated memory and closes the file descriptor.

The loader is built as a shared library (`lib_simpleloader.so`) and used by the launcher.

## Project structure

```text
01-SimpleLoader/
├── bin/                 # Generated launcher and shared library
├── launcher/
│   ├── launch.c
│   └── Makefile
├── loader/
│   ├── loader.c
│   ├── loader.h
│   └── Makefile
├── test/
│   ├── fib.c
│   └── Makefile
├── Makefile
└── README.md
```

## Prerequisites

- Linux on an x86-compatible system with 32-bit execution support
- GCC with 32-bit development libraries
- GNU Make

On Ubuntu/Debian (64-bit x86):

```bash
sudo apt update
sudo apt install build-essential gcc-multilib libc6-dev-i386
```

## Build and run

From the `01-SimpleLoader` directory, compile the loader, launcher and Fibonacci test program:

```bash
make
```

Run the included test:

```bash
make run
```

Expected output:

```text
User _start return value = 102334155
```

The test program calculates the 40th Fibonacci number and returns it through `_start()`.

To run another compatible, trusted ELF executable:

```bash
LD_LIBRARY_PATH=bin ./bin/launch ./path/to/executable
```

To remove generated binaries and the shared library:

```bash
make clean
```

## Limitations

- Supports only 32-bit little-endian x86 ELF executables (`ET_EXEC`).
- Loads only the segment containing the entry point, not all program segments.
- Does not support dynamic linking, general relocations or executables requiring the standard C runtime startup environment.
- Expects a callable entry point that returns an integer, rather than the conventional Linux process entry point.
- Executes code within the loader's own process without isolation. Use only trusted, compatible test binaries.

## Contributors

Developed as part of the CSE 231 Operating Systems course.

- [Satyajeet Singh](https://github.com/satyajeet-byte)
- [Sumit Kumar](https://github.com/Sumit4022)

The original assignment implementation is subject to course restrictions on public distribution.

