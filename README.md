# systems-programming-c

[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

C and x86-64 assembly programs. The `malloc` on `mmap` has its own repo: [mmap-allocator](https://github.com/iwang-1/mmap-allocator).

| Directory | What it is |
|---|---|
| `rcv-ballot-counter` | Ranked-choice vote tallying with linked vote lists and elimination rounds |
| `clock-and-treemap` | Clock state update from a packed hardware register, and a tree-map file renderer |
| `clock-assembly` | The clock update routine rewritten by hand in x86-64 assembly |
| `chester-parser` | Test-suite file parser built on a PEG grammar (packcc) |
| `colnorm` | A cache-friendlier column normalization |

Only the implementation files and their headers are here. Build files, test harnesses and input data are not included, so the code is for reading rather than building. Written for Linux (`colnorm.h` uses glibc's `error.h`).
