# TinyRT

**TinyRT** is a small bare-metal real-time kernel prototype written in C for the ARM Cortex-M3. It is being developed as a learning and systems-programming project to explore the mechanisms behind an RTOS: startup, task stacks, context switching, preemptive scheduling, memory management, critical sections, and timed blocking.

> **Project status:** Experimental. TinyRT is intended for education and experimentation, not yet for safety-critical, production, or unattended deployments. Interfaces and internal details may change as the kernel develops.

## Goals

- Understand and implement low-level Cortex-M exception and context-switching behaviour.
- Build a small task-management and scheduling system without relying on an RTOS framework.
- Explore fixed-priority preemptive scheduling, cooperative yielding, and timed blocking.
- Implement a small heap allocator suitable for a constrained bare-metal environment.
- Keep the application-facing API separate from kernel and hardware details.
- Make the implementation testable under QEMU and GDB.

## Current features

The following functionality has been implemented and exercised during development:

- Cortex-M3 startup code, vector table, linker script, and runtime initialization of `.data` and `.bss`.
- Task control blocks, task creation, task registration, lookup, termination, and deferred reclamation.
- Per-task stack allocation and initial exception-frame preparation.
- First-task launch through SVC and task context switching through PendSV.
- SysTick-driven timekeeping and time-slice preemption.
- Fixed-priority task selection, with lower numeric values representing higher priorities.
- Voluntary yielding and preempted-task state handling.
- Nested scheduler critical sections using `BASEPRI`, configured to defer PendSV while allowing the higher-priority SysTick interrupt to run.
- A heap allocator with aligned blocks, splitting, freeing, and adjacent free-block coalescing.
- Timed task blocking through `kernel_delay()` and a delayed-task list.
- Deferred delayed-task wake-up processing from PendSV context.
- Cleanup of delayed-task list nodes and reclamation of terminated task allocations.

The application-facing wrapper API is being consolidated. See [Public API](#public-api) for the intended interface and check the declarations in `include/tinyrt.h` before using it; names or signatures may still change during integration.

## Architecture

TinyRT separates the application-facing interface, kernel coordination, and low-level subsystems.

```text
Application
    |
    v
Public API (tinyrt.h / tinyrt.c)
    |
    v
Kernel services (kernel.h / kernel.c)
    |
    +---- Task management (task.h / task.c)
    |
    +---- Scheduler (scheduler.h / scheduler.c)
    |
    +---- Heap allocator (heap.h / heap.c)
    |
    +---- System tick (systick.h / systick.c)
    |
    v
Cortex-M3 hardware and exception mechanisms
```

### Subsystem responsibilities

| Subsystem | Responsibility |
|---|---|
| `startup.c` | Vector table, reset handler, runtime data initialization, and exception defaults. |
| `tinyrt.c` | Public API wrappers intended for application code. |
| `kernel.c` | Kernel initialization, service coordination, and the kernel-facing memory interface. |
| `task.c` | Task control blocks, task registry, task creation, initial stack setup, termination, and cleanup. |
| `scheduler.c` | Task selection, context-switch coordination, scheduler locking, and delayed-task management. |
| `systick.c` | System tick counter, timer configuration, time-slice accounting, and SysTick handling. |
| `heap.c` | Heap block management, allocation, freeing, splitting, and coalescing. |

### Repository layout

The project is organized approximately as follows. The exact file set can evolve as implementation is refactored.

```text
TinyRT/
├── app/
│   └── main.c
├── include/
│   ├── tinyrt.h
│   ├── kernel.h
│   ├── task.h
│   ├── scheduler.h
│   ├── systick.h
│   └── heap.h
├── src/
│   ├── startup.c
│   ├── tinyrt.c
│   ├── kernel.c
│   ├── task.c
│   ├── scheduler.c
│   ├── systick.c
│   └── heap.c
├── linker.ld
├── Makefile
├── README.md
├── LICENSE
└── .gitignore
```

## Scheduling model

### Task priorities

TinyRT uses fixed-priority scheduling:

- A lower numeric priority represents a higher scheduling priority.
- Priority `0` is the highest priority.
- The task subsystem currently defines `LOWEST_PRIORITY` as `50`; keep task priorities within the range supported by the current implementation.
- Equal-priority tasks are scheduled according to the scheduler's equal-priority rotation policy.

The scheduler also uses an idle task. When no application task is eligible to run, the idle task is selected.

### Task states

The task state model currently includes:

| State | Meaning |
|---|---|
| `TASK_CREATED` | TCB has been created but is not yet ready to execute. |
| `TASK_READY` | Task can be selected by the scheduler. |
| `TASK_RUNNING` | Scheduler has selected this task as the current task. |
| `TASK_PREEMPTED` | Task was interrupted by the scheduler's time-slice mechanism and can be selected again. |
| `TASK_YIELD` | Task voluntarily yielded and is excluded from the immediate selection decision. |
| `TASK_BLOCKED` | Task is waiting, for example for a delay to expire. |
| `TASK_SUSPENDED` | Task is suspended and is not eligible to run. |
| `TASK_TERMINATED` | Task has finished or requested termination and is awaiting safe cleanup. |

A task that returns from its task function reaches the kernel's task-exit path. An actively executing task's stack must not be reclaimed until execution has switched to another stack.

### Context switching

TinyRT uses Cortex-M exception mechanisms:

- **SVC** is used to launch the initial task.
- **SysTick** maintains the system tick and requests time-slice preemption.
- **PendSV** performs the deferred context switch.
- The task context uses the Process Stack Pointer (PSP); Handler mode uses the Main Stack Pointer (MSP).

On exception entry, the Cortex-M hardware stacks the basic exception frame. The PendSV handler saves and restores the software-saved registers around the scheduler call. The implementation is Cortex-M-specific and should be reviewed carefully when porting to another processor.

### Tick and time-slice units

The scheduler's time quantum is configured in SysTick ticks. A tick is not inherently one millisecond: its real-time duration depends on the processor clock and the SysTick reload configuration. Use the tick-count API for time measurements and do not assume milliseconds unless the clock configuration establishes a 1 ms tick.

### Delayed tasks

`kernel_delay(ticks)` blocks the calling task for the specified number of SysTick ticks. The scheduler records the task and its blocked timestamp in a delayed-task list. SysTick maintains time and causes deferred scheduling work; expired delayed entries are processed in scheduler/PendSV context rather than by traversing the list inside the SysTick handler.

Elapsed-time checks use unsigned tick subtraction so normal counter wraparound is handled, provided the delay is checked within the supported timing assumptions of the implementation.

## Memory management

TinyRT includes a small heap allocator intended for constrained embedded use.

Current allocator characteristics include:

- A block header containing total block size, availability, and a next-block pointer.
- Eight-byte block/payload alignment in the current Cortex-M3 build.
- Splitting of sufficiently large free blocks.
- Coalescing of adjacent free blocks.
- Detection of invalid and repeated frees in the allocator implementation.

The intended layering is:

- Application code uses `tinyrt_malloc()` and `tinyrt_free()`.
- Kernel subsystems use `kernel_malloc()` and `kernel_free()`.
- Only `kernel.c` calls the lower-level heap functions directly.
- `heap.c` owns the allocator's private block metadata and implementation.

Task stacks, TCBs, and delayed-task records consume heap space. Keep stack sizes and dynamic allocations appropriate for the configured heap. Allocation failure must be handled by the caller.

## Public API

The intended application-facing interface is declared in `include/tinyrt.h`. The wrapper layer is being finalized, so check the current header for the exact declarations before building an application against it.

The current API design is:

| API | Purpose |
|---|---|
| `tinyrt_init()` | Initialize the kernel and its required subsystems. |
| `tinyrt_is_initialized()` | Report whether kernel initialization completed. |
| `tinyrt_start()` | Start the scheduler and launch the first task. |
| `tinyrt_task_create()` | Create a task with an entry function, argument, stack size, and priority. |
| `tinyrt_delay(ticks)` | Block the calling task for a number of system ticks. |
| `tinyrt_yield()` | Voluntarily yield the processor. |
| `tinyrt_get_tick_count()` | Read the system tick counter. |
| `tinyrt_malloc(size)` | Allocate dynamic memory through the kernel. |
| `tinyrt_free(ptr)` | Free memory previously allocated through the public memory API. |

The public task handle is intended to be opaque (`tinyrt_task_t`). Application code should not inspect or modify internal TCB fields, scheduler state, stack pointers, or linked-list pointers.

### Application example

The following illustrates the intended usage pattern. It assumes the corresponding declarations are present in the current `tinyrt.h` implementation.

```c
#include <stddef.h>
#include <stdint.h>
#include "tinyrt.h"

static void sensor_task(void *arg)
{
    (void)arg;

    while (1) {
        /* Read or process sensor data. */
        tinyrt_delay(100U);
    }
}

static void communication_task(void *arg)
{
    (void)arg;

    while (1) {
        /* Handle communication. */
        tinyrt_yield();
    }
}

int main(void)
{
    tinyrt_init();

    if (tinyrt_task_create(sensor_task, NULL, 512U, 1U) == NULL) {
        while (1) { }
    }

    if (tinyrt_task_create(communication_task, NULL, 512U, 2U) == NULL) {
        while (1) { }
    }

    tinyrt_start();

    /* Normally not reached after scheduler startup. */
    while (1) { }
}
```

Task functions can return through the kernel's task-exit mechanism. Application code should use the public task API rather than calling internal functions such as `task_create()`, `kernel_delay()`, or `scheduler_prepare_start()` directly.

## Building

### Toolchain

A typical development environment requires:

- `arm-none-eabi-gcc` and the ARM embedded binutils (`objdump`, `readelf`, `gdb`).
- GNU Make.
- QEMU with the Cortex-M machine configured by the project.
- A terminal debugger such as `arm-none-eabi-gdb`.

### Build

From the repository root:

```bash
make
```

To remove generated build products before rebuilding, if the corresponding target is present in the Makefile:

```bash
make clean
make
```

The build uses the project's Makefile and linker script. The target is Cortex-M3/Thumb and the firmware is linked as a bare-metal image without a hosted operating-system runtime. Consult the current Makefile for output paths and available targets.

## Running and debugging

Run the firmware using the QEMU machine and command configured for the project. For interactive debugging, start QEMU with its GDB stub enabled (commonly on TCP port `1234`) and connect from another terminal:

```bash
arm-none-eabi-gdb <path-to-firmware.elf>
```

At the GDB prompt:

```gdb
target remote localhost:1234
break Reset_Handler
break PendSV_Handler
break Systick_Handler
continue
```

Useful kernel breakpoints include:

```gdb
break scheduler_schedule
break scheduler_wake_tasks
break kernel_delay
break task_exit_handler
```

Useful state to inspect includes:

```gdb
p current_task
p current_task->state
p system_ticks
p delayed_tasks_head
p task_count()
```

Some internal symbols may be `static` and therefore unavailable by name from GDB. Use the current source line, file-qualified breakpoint, or an available public/internal inspection function when needed.

For context-switch debugging, remember that GDB backtraces can be unreliable across manually switched task stacks. Prefer inspecting the current PC, PSP, current TCB, task state, and exception registers together.

## Validation performed

The following functional scenarios have been exercised in QEMU/GDB during development:

1. **Single delayed task:** a higher-priority task blocks for 100 ticks, a lower-priority task makes progress, and the delayed task resumes after its requested interval.
2. **Different delay durations:** three tasks use 100-, 200-, and 300-tick delays. Each task wakes, records an elapsed duration at or beyond its requested delay, and terminates.
3. **Consecutive delayed-list removal:** three delayed entries have expired by the time one wake-up scan runs. The scan marks each task ready, removes the consecutive entries, frees their delay records, and leaves `delayed_tasks_head == NULL`.
4. **Task-management stress:** repeated task creation, termination, cleanup, and heap reuse have been exercised during earlier scheduler testing.
5. **Scheduling scenarios:** equal-priority execution, different-priority preemption, yielding, task return, explicit termination, and idle-task cleanup have been exercised.

These are development tests, not a formal verification suite. They do not establish safety, hard real-time guarantees, complete race freedom, or exhaustive correctness across all inputs and interrupt timings.

## Current limitations and planned work

TinyRT is still evolving. Areas that require further implementation, integration, or validation include:

- Final integration and validation of the public `tinyrt.h` / `tinyrt.c` wrapper API.
- A low-power idle implementation (for example, an appropriately race-safe `WFI` path) if/when desired. `kernel_sleep()` should not be considered implemented merely because it is discussed in the design.
- Additional edge-case tests: zero-duration delay semantics, allocation failure, tick-counter wraparound, and termination/cancellation while a task is blocked.
- Broader scheduler and interrupt-interleaving tests.
- Further API documentation, examples, and automated regression tests.
- Porting beyond the current Cortex-M3 target, which would require a processor-specific context-switch and startup implementation.

## Contributing

Contributions, bug reports, documentation improvements, test cases, and design discussions are welcome.

Before opening a pull request:

1. Check existing issues and discussions to avoid duplicating work.
2. Keep changes focused and explain the problem or design decision they address.
3. Preserve the separation between the public API, kernel services, and internal subsystems.
4. Avoid exposing internal TCB fields, heap metadata, hardware registers, or scheduler internals through the public API unless there is a deliberate API-design reason.
5. Build the project and run the relevant QEMU/GDB tests. Include the commands and results in the pull request.
6. For changes to context switching, exception priorities, interrupt handlers, or memory management, describe the assumptions and add targeted validation evidence.
7. Use clear commit messages. Conventional Commit prefixes such as `feat:`, `fix:`, `refactor:`, `test:`, and `docs:` are encouraged.

By submitting a contribution, you agree that the contribution may be distributed under the project's MIT License. You retain the copyright to your contribution; the MIT License grants the project and its users the permissions stated in the license.

For substantial changes, open an issue or discussion first so the design can be reviewed before implementation.

## License

TinyRT is distributed under the [MIT License](LICENSE). The MIT License permits use, modification, distribution, sublicensing, and private or commercial use, subject to its conditions and copyright notice requirements.

Unless a file states otherwise, contributions to this repository are offered under the same MIT License.

---

TinyRT is a learning project. Feedback, questions, and carefully tested contributions are welcome.
