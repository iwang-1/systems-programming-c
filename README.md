# systems-programming-c

[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

C and x86-64 assembly programs. The `malloc` on `mmap` has its own repo: [mmap-allocator](https://github.com/iwang-1/mmap-allocator).

| Directory | What it is |
|---|---|
| `rcv-ballot-counter` | Ranked-choice vote tallying from a ballot file with linked vote lists, elimination rounds, tie and invalid-ballot handling, and log levels |
| `clock-and-treemap` | Clock state update from a packed hardware register, into seven-segment display bits, and a string key-value map on a binary search tree with printing, save and load |
| `clock-assembly` | The clock update routine rewritten by hand in x86-64 assembly |
| `chester-parser` | Test-suite file parser built on a PEG grammar (packcc) and a single-process runner that feeds input, checks output and exit codes, and writes result files |
| `colnorm` | A cache-friendlier column normalization, multithreaded with pthreads |

Only the implementation files and their headers are here. Build files, test harnesses and input data are not included, so the code is for reading rather than building. Written for Linux (`colnorm.h` uses glibc's `error.h`).
