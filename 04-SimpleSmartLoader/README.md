# SimpleSmartLoader

SimpleSmartLoader is a lightweight 32-bit ELF executable loader written in C for Linux. It extends SimpleLoader by loading program pages on demand instead of mapping segments before execution. It demonstrates demand paging, virtual memory, signal handling and memory protection.

## How it works

1. The launcher validates the input ELF executable.
2. The loader reads and validates the ELF header and program headers without mapping program segments.
3. It installs a `SIGSEGV` handler using `sigaction()` and calls the executable's `_start()` entry point.
4. When an unmapped address within a `PT_LOAD` segment is accessed, the handler maps a single 4 KB page at its required virtual address using `mmap()`.
5. The handler copies the file-backed portion of that page, leaves the remaining bytes zero-initialized and sets the segment's permissions using `mprotect()`.
6. Execution resumes at the faulting instruction. Further pages are loaded only when accessed.
7. The loader prints the return value and memory statistics, releases mapped pages and restores the previous signal handler.

## Project structure

```text
04-SimpleSmartLoader/
├── bin/
├── launcher/
│   ├── launch.c
│   └── Makefile
├── loader/
│   ├── loader.c
│   ├── loader.h
│   └── Makefile
├── test/
│   ├── fib.c
│   ├── sum.c
│   └── Makefile
├── Makefile
└── README.md
```

## Prerequisites

- Linux on x86 with 32-bit execution support, 4 KB pages and kernel 4.17 or later (`MAP_FIXED_NOREPLACE`).
- GCC with 32-bit development libraries and GNU Make.

On Ubuntu/Debian (64-bit x86):

```bash
sudo apt update
sudo apt install build-essential gcc-multilib libc6-dev-i386
```

## Build and run

From the `04-SimpleSmartLoader` directory:

```bash
make
```

Run the Fibonacci test:

```bash
make run-fib
```

Expected return value: `102334155`. Typically one page fault and one page allocation occur.

Run the array summation test:

```bash
make run-sum
```

Expected return value: `2048`. Typically three page faults and three page allocations occur.

Each test prints the return value, total number of handled page faults, page allocations and internal fragmentation in KB. Exact statistics depend on the executable layout produced by the compiler and linker. Internal fragmentation counts unused bytes outside the segment's in-memory extent within allocated pages; zero-initialized BSS is used memory, not fragmentation.

To run another compatible, trusted executable:

```bash
LD_LIBRARY_PATH=bin ./bin/launch ./path/to/executable
```

To remove generated binaries:

```bash
make clean
```

## Limitations

- Supports only 32-bit little-endian x86 `ET_EXEC` binaries with a callable `_start()` that returns an integer and no dynamic linking or standard runtime startup requirements.
- Does not support overlapping loadable segment pages, general relocations, swapping or page replacement.
- Address conflicts and invalid accesses terminate execution rather than replacing existing mappings.
- The signal-driven mapping approach is a Linux-specific educational demonstration, not a general POSIX signal-safe runtime.
- Loaded code executes inside the loader process without isolation. Use only trusted, compatible binaries.

## Contributors

Developed as part of the CSE 231 Operating Systems course.

- [Satyajeet Singh](https://github.com/satyajeet-byte)
- [Sumit Kumar](https://github.com/Sumit4022)

The original assignment implementation is subject to course restrictions on public distribution.

