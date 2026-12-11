# User-level round-robin scheduler

A preemptive round-robin scheduler that runs in user space on Linux.
A timer sends `SIGALRM` every quantum; the signal handler switches from the
running task back to the scheduler, which picks the next task from a
first-in, first-out ready queue.

## Build and run

```
make            # build everything that exists so far
make check      # check that the headers compile
make test       # build and run every test in tests/
make test-queue # build and run one test (tests/test_queue.c)
make run        # build and run the demo
make clean      # delete build output
```

Needs Linux with `gcc` and `make`. Compiled as C11 with POSIX features
turned on (`-std=c11 -D_XOPEN_SOURCE=700`).

## Layout

| Folder / file | What goes there | Task |
|---|---|---|
| `include/scheduler.h` | Public interface used by demo and tests | T03 |
| `include/sched_internal.h` | Functions the modules call on each other | T03 |
| `src/timer.c` | `sigaction` + `setitimer` | T08 |
| `src/signals.c` | `block_alarm` / `unblock_alarm` | T09 |
| `src/task.c` | `task_create`, `task_destroy` | T10, T11 |
| `src/queue.c` | Ready queue | T12 |
| `src/scheduler.c` | `sched_init`, `sched_run`, `task_yield`, SIGALRM handler | T14, T15, T16 |
| `tests/test_<name>.c` | One test program per file | all |
| `demo/` | Demo tasks and the demo `main()` | T19, T21 |

The Makefile picks up new files in these folders automatically.
