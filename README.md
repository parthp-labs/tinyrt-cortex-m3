# TinyRT

TinyRT is a small bare-metal real-time kernel prototype written in C for the ARM Cortex-M3. It is being developed as a learning project to explore low-level embedded software, exception handling, task management, scheduling, memory management, and real-time behaviour without relying on an existing RTOS.

The kernel is developed and tested on an ARM Cortex-M3 target under QEMU, with the GNU Arm Embedded Toolchain and GDB.

> **Project status:** Core task management, preemptive scheduling, dynamic memory management, and tick-based task delays have been implemented and exercised in QEMU/GDB tests. The application-facing wrapper API and header encapsulation are being consolidated. This is a prototype, not a production-certified RTOS.

## Features

- Bare-metal startup and interrupt vector table.
- Runtime initialization of `.data` and `.bss` sections.
- Cortex-M exception-based context switching using SVC and PendSV.
- Per-task stacks and task control blocks (TCBs).
- Task creation, registration, lookup, termination, and deferred reclamation.
- Fixed-priority scheduling; a lower numeric priority represents a higher scheduling priority.
- Round-robin behaviour for equal-priority runnable tasks.
- Time-slice preemption driven by SysTick.
- Cooperative task yielding.
- Tick-based task delays and a delayed-task linked list.
- Wake-up processing deferred to scheduler/PendSV context.
- A small heap allocator with aligned blocks, splitting, coalescing, and invalid/double-free checks.
- Nested scheduler critical sections using `BASEPRI`.

## Architecture

TinyRT separates the application-facing API from the kernel coordination layer and its internal subsystems.

```text
Application
    |
    v
 tinyrt.h / tinyrt.c       Public API and thin wrappers
    |
    v
 kernel.h / kernel.c       Kernel coordination and services
    |
    +-----------------------------+
    |          |         |         |
    v          v         v         v
task.c   scheduler.c  heap.c   systick.c
    |          |         |         |
    +----------+---------+---------+
               |
         Cortex-M hardware
       SVC / PendSV / SysTick
```

Applications should include **`tinyrt.h` only**. Headers such as `kernel.h`, `task.h`, `scheduler.h`, `heap.h`, and `systick.h` are internal interfaces and should not be required by application code.

### Main components

| Component | Responsibility |
|---|---|
| `startup.c` | Vector table, reset handler, and C runtime memory initialization. |
| `tinyrt.c` | Application-facing wrappers for the TinyRT API. |
| `kernel.c` | Kernel initialization, memory-service delegation, and task runtime services. |
| `task.c` | TCB management, task registry, initial stack construction, task exit, and idle cleanup. |
| `scheduler.c` | Task selection, context switching, scheduler locking, delayed-task registration, and wake-up processing. |
| `systick.c` | System tick counter and time-slice accounting. |
| `heap.c` | Internal heap allocator. |

## Repository layout

The project is organized approximately as follows:

```text
TinyRT/
├── app/
│   └── main.c
├── include/
│   ├── tinyrt.h
│   ├── kernel.h
│   ├── task.h
│   ├── scheduler.h
│   ├── heap.h
│   └── systick.h
├── src/
│   ├── startup.c
│   ├── tinyrt.c
│   ├── kernel.c
│   ├── task.c
│   ├── scheduler.c
│   ├── heap.c
│   └── systick.c
├── linker.ld
├── Makefile
└── README.md
```

The exact files may evolve as the public API and internal headers are finalized.

## Public API

The intended application interface is exposed through `include/tinyrt.h`. The wrapper layer is being finalized, so keep declarations and implementations in sync as the API is integrated.

The agreed API surface is:

| Function | Purpose |
|---|---|
| `tinyrt_init()` | Initialize the kernel and its required subsystems. |
| `tinyrt_is_initialized()` | Report whether kernel initialization has completed. |
| `tinyrt_start()` | Start scheduling and launch the initial task. |
| `tinyrt_task_create()` | Create a task with an entry function, argument, stack size, and priority. |
| `tinyrt_delay(ticks)` | Block the calling task for at least the requested number of system ticks. |
| `tinyrt_yield()` | Voluntarily yield the processor. |
| `tinyrt_get_tick_count()` | Read the system tick counter. |
| `tinyrt_malloc(size)` | Allocate memory from the kernel heap. |
| `tinyrt_free(ptr)` | Release memory previously allocated from the kernel heap. |

A task entry function has the form:

```c
void task_function(void *arg);
```

A task that returns from its entry function is handled by the kernel's task-exit path. Application code should not need to call internal functions such as `kernel_terminate()` directly.

### Example application

The following illustrates the intended public API. It assumes the corresponding wrapper declarations and implementations have been integrated into the current build.

```c
#include <stdint.h>
#include "tinyrt.h"

static void sensor_task(void *arg)
{
    (void)arg;

    while (1) {
        /* Read or process sensor data. */
        tinyrt_delay(100);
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

    tinyrt_task_create(sensor_task, NULL, 512, 1);
    tinyrt_task_create(communication_task, NULL, 512, 2);

    tinyrt_start();

    /* The scheduler normally takes control and does not return. */
    while (1) {
        __asm volatile("NOP");
    }
}
```

## Scheduling model

### Priorities

- A lower numeric value represents a higher priority.
- A higher numeric value represents a lower priority.
- Equal-priority runnable tasks are scheduled using the project's round-robin policy.

### Task states

The task manager uses the following states:

| State | Meaning |
|---|---|
| `TASK_CREATED` | TCB is being initialized. |
| `TASK_READY` | Task is eligible to be scheduled. |
| `TASK_RUNNING` | Scheduler has selected the task as the current task. |
| `TASK_YIELD` | Task voluntarily yielded and is excluded from the immediate selection decision. |
| `TASK_PREEMPTED` | Task was preempted and remains eligible according to priority. |
| `TASK_BLOCKED` | Task is waiting, including waiting for a delay to expire. |
| `TASK_SUSPENDED` | Task is temporarily ineligible for scheduling. |
| `TASK_TERMINATED` | Task has finished or requested termination and is awaiting cleanup. |

### Context switching

The kernel uses Cortex-M exception behaviour:

- **SVC** is used to enter the first task after scheduler preparation.
- **SysTick** advances the system tick count and requests preemption when the configured time slice expires.
- **PendSV** performs the task context switch at the lowest exception priority.
- The processor automatically stacks the basic exception frame, while the handler saves and restores the additional callee-saved registers.

The current time-slice setting is expressed in **system ticks**. Its duration in milliseconds depends on the configured SysTick reload value and processor clock.

## Task delays

`tinyrt_delay(ticks)` is intended to block the calling task for at least the requested number of system ticks.

At a high level:

1. The current task is marked `TASK_BLOCKED`.
2. A delayed-task entry records the task pointer, requested duration, and blocked timestamp.
3. The task yields execution through the scheduler.
4. SysTick advances the tick counter. Delayed-task wake-up checks run in deferred scheduler/PendSV context rather than traversing the delayed list in the SysTick handler.
5. Once the requested interval has elapsed, the task is changed to `TASK_READY` and its delayed-list entry is removed.
6. The scheduler selects it according to the normal priority policy.

Elapsed-time checks use unsigned tick subtraction so ordinary counter wraparound is handled for intervals that are checked within the counter's supported range.

## Memory management

TinyRT includes a small heap allocator intended for kernel objects and application allocations.

The allocator uses:

- A block header containing block size, availability, and a next pointer.
- Eight-byte block alignment.
- Block splitting when the remainder is large enough to form a valid free block.
- Coalescing of adjacent free blocks.
- Validation of pointers passed to the free operation, including double-free detection.

The heap region is defined by linker-provided symbols. Its size and location must agree with the memory map in `linker.ld`.

Memory ownership is layered:

- Applications use `tinyrt_malloc()` and `tinyrt_free()`.
- Kernel subsystems use `kernel_malloc()` and `kernel_free()`.
- Only the kernel memory-service implementation should call the low-level heap allocator directly.

Task memory must not be reclaimed while that task is still executing on its own stack. Terminated tasks are reclaimed later by the idle-task cleanup path after execution has switched to another stack.

## Critical sections

Scheduler critical sections use nested `BASEPRI` locking. The outermost lock saves and later restores the previous interrupt priority mask; nested lock/unlock calls adjust the lock depth.

The configured priority arrangement gives SysTick a higher priority than PendSV. Therefore, the scheduler lock prevents PendSV from running while a protected task-context operation is in progress, but it does **not** automatically prevent SysTick from interrupting that operation. SysTick should remain short and must not manipulate shared linked lists or heap structures without an appropriate synchronization design.

## Build

### Requirements

- ARM GNU Embedded Toolchain (`arm-none-eabi-gcc`, `arm-none-eabi-objdump`, and `arm-none-eabi-gdb`).
- QEMU with support for the configured ARM Cortex-M target.
- GNU Make.

Build from the repository root:

```bash
make
```

If the Makefile provides a clean target, a clean rebuild can be performed with:

```bash
make clean
make
```

The resulting ELF filename is determined by the Makefile (the current development build has used `tinyrt.elf`).

## Run and debug with QEMU/GDB

Use the QEMU command and machine configuration selected by the project to launch the ELF. For source-level debugging, start QEMU with its GDB server enabled and halted at startup, then connect with:

```bash
arm-none-eabi-gdb tinyrt.elf
```

At the GDB prompt, connect to the configured server address and port. For example, when using the default local port shown below:

```gdb
target remote localhost:1234
```

Useful breakpoints during kernel development include:

```gdb
break Reset_Handler
break scheduler_prepare_start
break PendSV_Handler
break Systick_Handler
break scheduler_schedule
break scheduler_wake_tasks
```

Useful state to inspect includes `current_task`, task TCB states, `system_ticks`, and `delayed_tasks_head` (when debugging the scheduler implementation).

## Validation performed

The following behaviours have been exercised manually using QEMU and GDB during development:

- Initial task launch through the scheduler startup path.
- Equal-priority task time-slice preemption.
- Different-priority task selection.
- A single application task continuing to run across timer-driven scheduling.
- Natural task-function return and explicit task termination.
- Deferred cleanup and reuse of terminated task allocations.
- Repeated task creation and reclamation stress testing.
- Cooperative yield combined with timer preemption.
- A single task delaying while another task executes.
- Multiple tasks using different delay durations.
- Multiple expired delayed-task entries being removed consecutively during one wake-up scan.
- Delayed-list cleanup and task resumption after expiration.

These are development tests, not a formal verification or a guarantee of production reliability. Re-run the tests after changes to task selection, context switching, memory management, or critical-section handling.

## Current limitations and planned work

The project is intentionally incremental. Features that are not yet implemented or fully validated should not be treated as available API functionality. Areas for future work include:

- Final integration and clean-build validation of the public `tinyrt.h` wrapper API.
- A low-power idle implementation using the Cortex-M `WFI` instruction, with correct wake-up and race handling.
- Further delay edge cases, including zero-duration semantics, allocation failure, and tick-counter wraparound.
- Defined behaviour for terminating or cancelling a task while it is delayed.
- Additional synchronization primitives and inter-task communication, if required by the project's goals.
- Broader automated tests and hardware validation beyond QEMU.

## Design goals

TinyRT is primarily an educational kernel project. The implementation aims to make the underlying mechanisms understandable and explicit:

- Keep the application API small and stable.
- Keep hardware and scheduler details behind internal subsystem interfaces.
- Use clear ownership rules for task stacks, TCBs, and heap allocations.
- Keep interrupt handlers short and defer nontrivial work where practical.
- Validate each kernel feature with observable QEMU/GDB tests before building on it.

## License

No license has been specified yet. Add a `LICENSE` file before redistributing the project or accepting external contributions.
