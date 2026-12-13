# Operating Systems Projects

A collection of five mini projects implemented in C and C++ as part of the CSE 231 Operating Systems course at IIIT Delhi. These projects explore core operating system concepts through hands-on implementations using Linux system calls and POSIX APIs.

## Projects

| Project | Description | Language |
| --- | --- | --- |
| [01 SimpleLoader](./01-SimpleLoader/) | A lightweight 32-bit ELF loader that loads the segment containing the entry point into memory and executes it. Demonstrates ELF parsing, memory mapping and executable loading. | C |
| [02 SimpleShell](./02-SimpleShell/) | A Unix-like shell supporting command execution, multi-stage pipelines, command history and execution statistics. Demonstrates process creation, inter-process communication and signal handling. | C |
| [03 SimpleScheduler](./03-SimpleScheduler/) | A preemptive Round Robin process scheduler with configurable CPU slots and time quantum. Uses signals to pause and resume jobs while preserving their execution state and tracks waiting and completion times. | C |
| [04 SimpleSmartLoader](./04-SimpleSmartLoader/) | An extension of SimpleLoader that loads 4 KB pages on demand using a custom page-fault handler. Reports page faults, page allocations and internal fragmentation. | C |
| [05 SimpleMultithreader](./05-SimpleMultithreader/) | A header-only parallel loop execution framework using POSIX threads and C++11 lambdas. Supports single and nested loops, workload partitioning and execution-time measurement. | C++ |

## Repository Structure

```text
Operating-Systems-Projects/
├── 01-SimpleLoader/
├── 02-SimpleShell/
├── 03-SimpleScheduler/
├── 04-SimpleSmartLoader/
├── 05-SimpleMultithreader/
├── .gitignore
└── README.md
```

## Getting Started

Each project is independently buildable and contains its own Makefile, test programs and README with detailed usage instructions.

The projects are designed for Linux and require GCC or G++, GNU Make and, for the ELF loaders, 32-bit x86 development and execution support.

Navigate to the desired project directory and run `make` to build it. Refer to its individual README for execution commands, dependencies and limitations.

## Acknowledgements

These projects are revised and improved versions of implementations originally developed during the CSE 231 Operating Systems course at IIIT Delhi.

The implementations in this repository are not the original coursework submissions. They have been subsequently refined through bug fixes, architectural improvements, enhanced error handling, code restructuring, and updated documentation for educational purposes and further exploration of operating system concepts.

## Contributors

- [Satyajeet Singh](https://github.com/satyajeet-byte)
- [Sumit Kumar](https://github.com/Sumit4022)
