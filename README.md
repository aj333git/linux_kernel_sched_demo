# Linux Process Scheduling, Preemption and Context Switching

![Language](https://img.shields.io/badge/Language-C-blue)
![Platform](https://img.shields.io/badge/Platform-Linux_Kernel-yellow)
![Type](https://img.shields.io/badge/Type-Kernel_Module-green)
![Purpose](https://img.shields.io/badge/Purpose-Educational-orange)

> A hands-on Linux kernel module that connects **operating system theory** with **practical kernel programming**.

---

## Table of Contents

- [Overview](#overview)
- [Scheduler Fundamentals](#scheduler-fundamentals)
- [Context Switching](#context-switching)
- [Preemption](#preemption)
- [Sleeping and Waking](#sleeping-and-waking)
- [Scheduling Policies and Priorities](#scheduling-policies-and-priorities)
- [API Reference](#api-reference)
- [Project Architecture](#project-architecture)
- [Getting Started](#getting-started)
- [Kernel Logs](#kernel-logs)
- [Testing Scheduling Policies](#testing-scheduling-policies)
- [Source Code Exploration](#source-code-exploration)
- [Important Notes](#important-notes)
- [Learning Outcomes](#learning-outcomes)
- [References](#references)

---

## Overview

The **scheduler** decides which task runs on a CPU, when it stops, and what runs next.

This project does **not** implement a new scheduler. It uses kernel threads and existing kernel APIs to demonstrate:

| Concept | Key Interfaces |
|---|---|
| Context switching | `schedule()` |
| Preemption control | `preempt_disable()`, `preempt_enable()` |
| Voluntary rescheduling | `cond_resched()` |
| Sleeping and waking | `schedule_timeout_interruptible()`, wait queues |
| Thread lifecycle | `kthread_run()`, `kthread_stop()` |

---

## Scheduler Fundamentals

### Task States

| State | Description |
|---|---|
| `TASK_RUNNING` | Running, or ready to run |
| `TASK_INTERRUPTIBLE` | Sleeping; can be woken by events or signals |
| `TASK_UNINTERRUPTIBLE` | Sleeping; ignores ordinary signals |
| `__TASK_STOPPED` | Execution stopped |
| `TASK_DEAD` | Task has terminated |

### Task Lifecycle

```mermaid
stateDiagram-v2
    [*] --> Runnable : created and woken
    Runnable --> Running : selected by scheduler
    Running --> Runnable : preempted or yields
    Running --> Sleeping : blocks or waits
    Sleeping --> Runnable : wake-up event
    Running --> Dead : exits
    Dead --> [*]
```

> [!NOTE]
> Both **Runnable** and **Running** are represented by `TASK_RUNNING`.

---

## Context Switching

A **context switch** saves the execution state of one task and restores the state of another.

```mermaid
flowchart TD
    A["Worker 1 running"] --> B["schedule()"]
    B --> C["Select next runnable task"]
    C --> D["context_switch()"]
    D --> E["Handle memory context"]
    E --> F["switch_to(): switch processor state"]
    F --> G["Worker 2 running"]
```

| Internal Function | Purpose |
|---|---|
| `context_switch()` | Coordinates the task switch |
| `switch_mm()` / `switch_mm_irqs_off()` | Switches the address space when needed |
| `switch_to()` | Performs the architecture-specific CPU switch |

> [!WARNING]
> These are scheduler internals. A kernel module must **not** call them directly.

> [!TIP]
> Kernel threads have no user address space of their own, so switching to one does not require loading a new user memory map.

---

## Preemption

**Preemption** means the current task is interrupted so another task can run.

| Type | When It Happens |
|---|---|
| **User preemption** | Before returning to user mode from a system call, interrupt, or exception |
| **Kernel preemption** | While running in kernel mode, at a point where rescheduling is safe |

### The `need_resched` Flag

The kernel sets this flag to indicate that a reschedule is required. `need_resched()` checks it.

### Preemption Counter

```mermaid
flowchart LR
    A["Preemptible"] -->|"preempt_disable()"| B["Preemption disabled"]
    B -->|"preempt_enable()"| A
```

```c
preempt_disable();

/* Short, non-sleeping critical section */

preempt_enable();
```

> [!CAUTION]
> Never sleep inside a region where preemption is disabled.

> [!NOTE]
> `preempt_count()` also tracks interrupt context. Its behavior depends on the kernel's preemption configuration.

### When Kernel Preemption Can Occur

- An interrupt returns to preemptible kernel code.
- Preemption becomes enabled again and a reschedule is pending.

A task can also give up the CPU **voluntarily** by blocking or calling `schedule()`.

### Yielding the CPU

| Context | Interface | Notes |
|---|---|---|
| Userspace | `sched_yield()` | Yields the processor |
| Kernel | `cond_resched()` | Conditional rescheduling point; may do nothing on some preemption models |

Yielding does **not** guarantee that any particular task runs next.

---

## Sleeping and Waking

A task waiting for a timer or event sleeps instead of consuming CPU time.

```mermaid
flowchart LR
    A["Running"] --> B["Sleep request"]
    B --> C["Sleeping"]
    C --> D["Event or timeout"]
    D --> E["Runnable"]
    E --> F["Running again"]
```

| Function | Purpose |
|---|---|
| `schedule_timeout()` | Sleeps with a timeout; set the task state first |
| `schedule_timeout_interruptible()` | Sets the state and sleeps interruptibly |
| `wake_up_process()` | Wakes a specific task |
| `wait_event_interruptible()` | Waits for a condition |
| `wait_event_interruptible_timeout()` | Waits for a condition or timeout |

---

## Scheduling Policies and Priorities

### Policies

| Policy | Class | Behavior |
|---|---|---|
| `SCHED_NORMAL` | Fair | Default time-sharing policy |
| `SCHED_FIFO` | Real-time | Runs until it blocks, yields, or is preempted by a higher-priority task |
| `SCHED_RR` | Real-time | Like FIFO, with time slices among tasks of equal priority |

> [!NOTE]
> Linux 6.6 introduced **EEVDF** scheduling in the fair scheduling class, replacing the earlier CFS task-selection approach.

### Priorities

| Setting | Range | Meaning |
|---|---|---|
| Nice value | `-20` to `+19` | Lower value gets a larger CPU share |
| Real-time priority | `1` to `99` | Higher value gets higher priority |

### Soft vs Hard Real-Time

| Soft Real-Time | Hard Real-Time |
|---|---|
| Aims to meet deadlines | Guarantees deadlines under defined assumptions |
| Occasional misses are tolerated | Misses are unacceptable |

Standard Linux real-time scheduling generally provides **soft real-time** behavior.

---

## API Reference

### Kernel APIs

| API | Purpose |
|---|---|
| `current` | References the current task |
| `kthread_run()` | Creates and starts a kernel thread |
| `kthread_should_stop()` | Checks whether the thread was asked to stop |
| `kthread_stop()` | Requests termination and waits for the thread |
| `schedule()` | Invokes the scheduler |
| `cond_resched()` | Provides a conditional rescheduling point |
| `need_resched()` | Checks whether rescheduling is needed |
| `preempt_disable()` | Disables kernel preemption |
| `preempt_enable()` | Re-enables kernel preemption |
| `preempt_count()` | Reads preemption accounting |

### Userspace APIs

| API | Purpose |
|---|---|
| `nice()` | Adjusts the caller's nice value |
| `getpriority()` / `setpriority()` | Gets or sets the nice value |
| `sched_getscheduler()` / `sched_setscheduler()` | Gets or sets the scheduling policy |
| `sched_getparam()` / `sched_setparam()` | Gets or sets scheduling parameters |
| `sched_get_priority_min()` / `sched_get_priority_max()` | Gets the priority range |
| `sched_yield()` | Yields the processor |

---

## Project Architecture

The module creates **two kernel threads**. Each repeatedly runs a workload, toggles preemption, offers a rescheduling point, and sleeps.

```mermaid
flowchart TD
    M["scheduler_demo module"] --> W1["Worker 1"]
    M --> W2["Worker 2"]
    W1 --> L["Workload, preemption control, cond_resched, sleep"]
    W2 --> L
    L --> S["Linux scheduler decides who runs"]
```

### Project Structure

```text
linux-scheduler-demo/
├── scheduler_demo.c    # Kernel module source
├── Makefile            # Build rules
└── README.md           # Documentation
```

---

## Getting Started

### Requirements

- Linux system with matching kernel headers
- GCC and Make

### Install Dependencies (Ubuntu/Debian)

```bash
sudo apt update
sudo apt install build-essential linux-headers-$(uname -r)
```

### Build

```bash
git clone <YOUR_REPOSITORY_URL>
cd linux-scheduler-demo
make
```

### Run

```bash
# Load the module
sudo insmod scheduler_demo.ko

# Confirm it is loaded
lsmod | grep scheduler_demo

# Watch kernel logs (Ctrl+C to exit)
sudo dmesg -w
```

### Unload and Clean

```bash
sudo rmmod scheduler_demo
make clean
```

> [!WARNING]
> A faulty kernel module can crash the system. Test inside a virtual machine.

---

## Kernel Logs

Sample output:

```text
Linux Scheduler Demonstration
SCHED: Worker 1 started
SCHED: Worker 2 started
SCHED: Worker 1 running: 0
SCHED: Worker 2 running: 0
SCHED: Disabling preemption
SCHED: Preemption enabled again
SCHED: Task scheduler_worker_1 is yielding execution
SCHED: Task scheduler_worker_1 going to sleep
SCHED: Worker 2 running: 1
SCHED: Task scheduler_worker_1 resumed execution
```

> [!NOTE]
> Message order can vary between runs because scheduling is dynamic.

---

## Testing Scheduling Policies

Use these userspace tools with your own test program:

```bash
# Show priority ranges for each policy
chrt -m

# Run with SCHED_FIFO at priority 50
sudo chrt -f 50 ./your_program

# Run with SCHED_RR at priority 50
sudo chrt -r 50 ./your_program

# Run with a nice value of 10
nice -n 10 ./your_program

# Inspect an existing process
chrt -p <PID>
```

> [!CAUTION]
> A busy real-time task can make the system unresponsive.

---

## Source Code Exploration

| Path | Contents |
|---|---|
| `kernel/sched/core.c` | Core scheduler |
| `kernel/sched/fair.c` | Fair scheduling class |
| `kernel/sched/rt.c` | Real-time scheduling class |
| `kernel/entry/common.c` | Generic kernel entry and exit handling |
| `include/linux/sched.h` | Task structures and declarations |
| `include/linux/preempt.h` | Preemption interfaces |
| `include/linux/kthread.h` | Kernel thread interfaces |
| `arch/x86/include/asm/switch_to.h` | x86 context switching |

Run from the root of the kernel source tree:

```bash
grep -n "context_switch" kernel/sched/core.c
grep -n "preempt" include/linux/preempt.h
grep -rn "need_resched" include/linux/
```

---

## Important Notes

- This is an **educational demonstration**, not a scheduler replacement.
- The Linux scheduler performs context switches; the module does not choose which worker runs.
- Modules should not manipulate rescheduling flags directly.
- `preempt_disable()` does **not** disable hardware interrupts.
- Behavior depends on kernel version, architecture, configuration, and workload.

---

## Learning Outcomes

After completing this project, you should be able to:

- [ ] Explain how Linux schedules runnable tasks
- [ ] Describe what happens during a context switch
- [ ] Distinguish user preemption from kernel preemption
- [ ] Create and stop kernel threads
- [ ] Explain how tasks sleep and wake
- [ ] Compare normal and real-time scheduling policies
- [ ] Navigate the scheduler source code

---

## References

- [Linux Kernel Documentation](https://docs.kernel.org/)
- [Linux Scheduler Documentation](https://docs.kernel.org/scheduler/)
- [Linux Kernel Source](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git)
- [Linux Kernel Module Programming Guide](https://sysprog21.github.io/lkmpg/)
- [sched(7)](https://man7.org/linux/man-pages/man7/sched.7.html)
- [sched_setscheduler(2)](https://man7.org/linux/man-pages/man2/sched_setscheduler.2.html)
- [sched_yield(2)](https://man7.org/linux/man-pages/man2/sched_yield.2.html)
