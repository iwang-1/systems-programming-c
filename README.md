# systems-programming-c

C and x86-64 assembly programs from a computer systems course.

| Directory | What it is |
|---|---|
| `rcv-ballot-counter` | Ranked-choice vote tallying with linked vote lists and elimination rounds |
| `clock-and-treemap` | Clock state update from a packed hardware register, and a tree-map file renderer |
| `clock-assembly` | The clock update routine rewritten by hand in x86-64 assembly |
| `chester-parser` | Test-suite file parser built on a PEG grammar (packcc) |
| `allocator-and-colnorm` | An explicit-free-list `malloc` on top of `mmap`, and a cache-friendlier column normalization |

Only the implementation files and their headers are here. Build files, test harnesses and input data are not included, so the code is for reading rather than building. Written for Linux (`colnorm.h` uses glibc's `error.h`).
