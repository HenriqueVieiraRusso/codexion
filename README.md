*This project has been created as part of the 42 curriculum by hevieira.*

# Codexion

## Description

Codexion is a concurrency simulation written in C with POSIX threads.
`number_of_coders` coders sit around a table, with one USB dongle between
each pair of neighbors. To compile, a coder needs **both** of their dongles.
Each coder loops: **compile → debug → refactor**.

A coder burns out if they do not start compiling within `time_to_burnout` ms
of the start of their last compile (or of the simulation). The simulation
stops when a coder burns out, or when every coder has compiled at least
`number_of_compiles_required` times.

Extra rules compared to the classic Dining Philosophers:
- **Dongle cooldown**: a released dongle cannot be taken again for
  `dongle_cooldown` ms.
- **Scheduler**: when several coders want the same dongle, it is granted
  with `fifo` (first request first) or `edf` (earliest deadline first,
  deadline = last compile start + `time_to_burnout`).
- A **priority queue (binary heap)** stores the waiting requests of each dongle.

## Instructions

```sh
make            # builds ./codexion (cc -Wall -Wextra -Werror -pthread)
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

Examples:
```sh
./codexion 1 800 200 200 200 10 0 fifo      # burns out at ~800
./codexion 5 2000 200 200 200 10 0 fifo     # no burnout, stops after 10 compiles each
./codexion 5 500 200 200 200 10 0 fifo      # infeasible: burns out at ~500
./codexion 5 3000 200 200 200 10 400 edf    # with cooldown
```

All arguments are mandatory. Numbers must be non-negative integers
(<= INT_MAX), `number_of_coders` and `number_of_compiles_required` must be
at least 1, and `scheduler` must be exactly `fifo` or `edf`. Otherwise the
program prints an error and returns 1.

Other rules: `make clean`, `make fclean`, `make re`.

### Files

| File | Content |
|---|---|
| `codexion.h` | structs and prototypes |
| `main.c` | starts and joins the threads, frees everything |
| `init.c` | argument parsing and initialisation |
| `coder.c` | the coder thread: compile → debug → refactor |
| `dongle.c` | the arbitration: who gets the dongles |
| `heap.c` | the priority queue (and the priority rule) |
| `monitor.c` | the monitor thread: burnout and end detection |
| `utils.c` | time, precise sleep, waiting, logging |

## Blocking cases handled

**Deadlock (Coffman's conditions).** A deadlock needs all four conditions:
mutual exclusion, hold and wait, no preemption, and circular wait.
A coder takes **both dongles at once**, inside one critical section, only when
both are available. A coder never holds one dongle while waiting for the other,
so *hold and wait* can never happen, and neither can a deadlock.
There is only one arbitration mutex, so there is no lock-ordering deadlock
either (the print mutex is only ever taken *after* the arbitration mutex,
never the other way round).

**Starvation / fairness.** Every request goes into the queue (heap) of both of
the coder's dongles. The request at the top of a queue has priority: a coder
cannot take a dongle while its neighbor has a better request for it **and**
that neighbor could take both of its own dongles right now. If the neighbor
cannot compile anyway (one of its other dongles is busy or cooling down), it
does not block anyone, so dongles never stay idle for nothing.
Among the coders who can compile, the best request in the queue order
(`fifo` or `edf`) always wins, so the system always makes progress.
With `edf`, the coder closest to burning out is served first.

**Cooldown.** When dongles are released, their `free_at` is set to
`now + dongle_cooldown`. A dongle is only free when `taken == 0` and
`now >= free_at`. A waiting coder sleeps exactly until that time, so no delay
builds up from one compile to the next.

**Precise burnout detection.** A separate monitor thread checks every coder
every 0.5 ms. When `now - last_compile > time_to_burnout`, it prints
`burned out` immediately (well within the 10 ms limit). All sleeps are done in
small steps (`sleep_ms`), so the timing stays precise and the threads stop
quickly once the simulation ends. All coders start at the same moment
(a common start time), so they begin in sync.

**Log serialization.** Every line is printed while holding `print_lock`.
A coder prints its two `has taken a dongle` lines and its `is compiling` line
in one single critical section, so another coder's line can never come in
between. The monitor sets `stop` and prints `burned out` in the same critical
section, and every print checks `stop` first: `burned out` is always the last
line.

**Single coder.** There is only one dongle: the coder takes it, can never
compile, and burns out at `time_to_burnout`.

**Borderline case.** With `5 3000 200 200 200 10 800`, a dongle can only be
used once every 1000 ms (200 compile + 800 cooldown), and only 2 coders can
compile at the same time. Some coder must therefore wait exactly
3 × 1000 = 3000 ms = `time_to_burnout`. The simulation stays exactly on the
1000 ms grid, but a pause of a few ms from the OS can make a coder burn out.

## Thread synchronization mechanisms

| Primitive | Protects |
|---|---|
| `pthread_mutex_t lock` | all dongles (`taken`, `free_at`, queues), `tickets`, and every coder's `last_compile` and `compiles` |
| `pthread_mutex_t print_lock` | the output and the `stop` flag |

- **Coders ↔ dongles:** `take_dongles` locks `lock`, adds a request to both
  queues, and checks `can_take`. If it cannot take them, `wait_a_bit` unlocks
  `lock`, sleeps (until the cooldown ends, 0.5 ms at most) and locks it again.
  Taking, releasing and checking always happen with `lock` held, so two
  coders can never hold the same dongle (no dongle duplication).
- **Coders → monitor:** `last_compile` and `compiles` are written by the
  coder and read by the monitor, both with `lock` held: no data race.
- **Monitor → coders:** the monitor sets `stop` with `print_lock` held.
  Coders read it with `is_stopped()`, which also takes `print_lock`.
- **Example race prevented:** without `print_lock`, a coder could print
  `is debugging` right after the monitor printed `burned out`. Here the check
  of `stop` and the `printf` happen in the same critical section as the
  monitor's `stop = 1` and `printf`, so this is impossible.

A single arbitration mutex was chosen on purpose: a coder must look at both
of its dongles **and** its neighbors' dongles at the same time to decide
fairly. With one mutex this check is atomic, simple, and cannot deadlock.
It still protects the state of every dongle with a mutex. A condition
variable was not needed: waiting coders sleep exactly until the next cooldown
ends.

No global variables are used: everything lives in one `t_sim` struct that
every thread receives through a pointer.

## Resources

- [POSIX threads (man pthread_create, pthread_mutex_lock)](https://man7.org/linux/man-pages/man7/pthreads.7.html)
- [Dining philosophers problem](https://en.wikipedia.org/wiki/Dining_philosophers_problem)
- [Deadlock and Coffman conditions](https://en.wikipedia.org/wiki/Deadlock_(computer_science))
- [Earliest deadline first scheduling](https://en.wikipedia.org/wiki/Earliest_deadline_first_scheduling)
- [Binary heap](https://en.wikipedia.org/wiki/Binary_heap)
- [Valgrind Helgrind manual](https://valgrind.org/docs/manual/hg-manual.html)

### Use of AI

<!-- Describe honestly how you used AI. Example: -->
AI (Claude) was used to:
- explain the subject and the evaluation sheet, and compare different designs;
- write a first version of the code, which I then read, tested and
  understood line by line (parsing, heap, arbitration, monitor);
- write a test script that checks the logs (last line, dongle lines,
  cooldown gaps) and run valgrind / helgrind / drd / ThreadSanitizer.
