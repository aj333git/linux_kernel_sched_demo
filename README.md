Linux Process Scheduling, Preemption and Context Switching

A hands-on Linux kernel module project to understand how the Linux kernel manages process scheduling, context switching, kernel preemption, sleeping, waking, task priorities, and real-time scheduling policies.

This project demonstrates important Linux scheduler concepts through kernel threads and kernel APIs.

The goal is to connect operating system theory with practical Linux kernel programming.
Table of Contents

    Introduction
    Project Objectives
    Linux Scheduler Architecture
    Context Switching
    Preemption in Linux
    Kernel Preemption
    Sleeping and Waking Up Processes
    Linux Scheduling Policies
    Process Priorities and Nice Values
    Yielding Processor Time
    Important Linux Scheduler APIs
    Project Architecture
    Project Structure
    Requirements
    Compilation and Execution
    Understanding Kernel Logs
    Testing Scheduling Policies
    Linux Kernel Source Code Exploration
    Important Notes
    Learning Outcomes

1. Introduction

Process scheduling is one of the most important responsibilities of an operating system.

A modern operating system can have hundreds or thousands of processes and threads, but the CPU has limited execution resources.

The scheduler decides:

    Which process should execute next.
    When a running process should stop executing.
    When another process should receive CPU time.
    How higher-priority tasks should be scheduled.
    How sleeping processes should become runnable again.
    How CPU execution state should be switched between tasks.

Linux provides a sophisticated scheduling subsystem to manage these operations.

This project demonstrates the fundamental concepts of Linux process scheduling using a custom Linux kernel module.

Instead of implementing a scheduler from scratch, the module uses existing Linux kernel scheduling interfaces to demonstrate how the scheduler works.
What does this project demonstrate?
text

                 LINUX PROCESS SCHEDULER
                           |
          +----------------+----------------+
          |                |                |
          v                v                v
    Context Switching  Preemption      Task Scheduling
          |                |                |
          v                v                v
     schedule()       need_resched     SCHED_NORMAL
     switch_to()      preempt_count    SCHED_FIFO
     switch_mm()      preempt_disable  SCHED_RR
          |                |                |
          +----------------+----------------+
                           |
                           v
                  Kernel Thread Execution
                           |
                           v
                 Sleeping and Waking Up

2. Project Objectives

The primary objectives are:

    Understand Linux process scheduling.
    Understand context switching between kernel threads.
    Understand voluntary and involuntary preemption.
    Explore kernel preemption mechanisms.
    Understand the purpose of need_resched.
    Explore the preemption counter.
    Understand sleeping and waking up tasks.
    Explore Linux real-time scheduling policies.
    Understand nice values and process priorities.
    Learn how kernel threads are created and terminated.
    Explore scheduler-related kernel APIs.

Processor affinity is intentionally excluded from this project.
3. Linux Scheduler Architecture

The Linux scheduler is responsible for selecting which runnable task should execute on a CPU.

A task can be in different execution states.

Common task states include:
Task State	Description
TASK_RUNNING	Runnable or currently running
TASK_INTERRUPTIBLE	Sleeping and can be awakened by signals or events
TASK_UNINTERRUPTIBLE	Sleeping without responding to ordinary signals
TASK_STOPPED	Task has been stopped
TASK_DEAD	Task has terminated

A simplified scheduler execution flow:
text

              TASK CREATED
                   |
                   v
              TASK_RUNNING
                   |
                   v
             CPU EXECUTION
                   |
          +--------+--------+
          |                 |
          v                 v
     PREEMPTED           BLOCKED
          |                 |
          v                 v
     TASK RUNNABLE       TASK SLEEPING
          |                 |
          |                 v
          |             WAKEUP EVENT
          |                 |
          +--------<--------+
                   |
                   v
             CPU EXECUTION

The scheduler selects an appropriate runnable task according to its scheduling class and scheduling policy.
4. Context Switching

Context switching is the process of switching CPU execution from one task to another.

For example, suppose two kernel threads exist:

    Worker 1
    Worker 2

Initially, Worker 1 is running.

When the scheduler decides to execute Worker 2, the CPU state of Worker 1 is saved and the execution state of Worker 2 is restored.
Context switching flow
text

             WORKER 1 RUNNING
                    |
                    v
               schedule()
                    |
                    v
          Select Next Runnable Task
                    |
                    v
              context_switch()
                    |
             +------+------+
             |             |
             v             v
         switch_mm()    switch_to()
             |             |
             +------+------+
                    |
                    v
             WORKER 2 RUNNING

Important kernel functions
Function	Purpose
schedule()	Invokes the scheduler
context_switch()	Performs task context switching
switch_mm()	Handles memory-management context switching when necessary
switch_to()	Performs architecture-specific processor context switching

These functions are internal kernel implementation details.

A normal kernel module should not directly invoke context_switch(), switch_mm(), or switch_to().

The scheduler invokes them when a context switch is required.
What happens during a context switch?

    The scheduler identifies the next runnable task.
    The previous task's execution state is preserved.
    The next task's memory-management context is handled.
    Architecture-specific processor state is switched.
    The next task continues execution.

Context switching is necessary for multitasking.
5. Preemption in Linux

Preemption means interrupting the currently executing task so another task can execute.

Linux supports different forms of preemption.

The two important types are:

    User preemption.
    Kernel preemption.

5.1 User Preemption

User preemption occurs when the kernel is preparing to return from kernel mode to user mode and determines that another task should execute.

It can happen when returning from:

    A system call.
    An interrupt handler.

User preemption flow
text

             USER APPLICATION
                    |
                    v
              SYSTEM CALL
                    |
                    v
               KERNEL MODE
                    |
                    v
             KERNEL EXECUTION
                    |
                    v
            CHECK need_resched
                    |
             +------+------+
             |             |
             v             v
            YES            NO
             |             |
             v             |
          schedule()       |
             |             |
             v             |
       ANOTHER TASK        |
             |             |
             +------+------+
                    |
                    v
              USER MODE

The architecture-dependent kernel entry and exit code handles these checks.
5.2 The need_resched Flag

Linux uses the need_resched mechanism to indicate that rescheduling should occur.

Important functions:
Function	Purpose
need_resched()	Checks whether rescheduling is needed
set_tsk_need_resched()	Sets the rescheduling flag
clear_tsk_need_resched()	Clears the rescheduling flag

Conceptually:
c

if (need_resched()) {
    schedule();
}

This is a conceptual example, not a general-purpose module implementation.

These interfaces are internal kernel scheduling mechanisms.
6. Kernel Preemption

Kernel preemption allows a task executing in kernel mode to be interrupted and replaced by another runnable task when rescheduling is safe.

However, kernel preemption cannot occur arbitrarily.

The kernel must ensure that the current task is not inside a non-preemptible critical section.
6.1 Preemption Counter

Linux uses preemption accounting to track situations in which preemption is disabled.

Conceptually:
text

          preempt_count = 0
                  |
                  v
          Kernel Preemptible
                  |
                  v
           preempt_disable()
                  |
                  v
          preempt_count > 0
                  |
                  v
       Kernel Preemption Disabled
                  |
                  v
            preempt_enable()
                  |
                  v
          preempt_count = 0
                  |
                  v
       Kernel Preemption Allowed

6.2 Important APIs
c

preempt_disable();

/* Critical section */

preempt_enable();

Other useful APIs:
API	Purpose
preempt_disable()	Disables kernel preemption
preempt_enable()	Re-enables kernel preemption
preempt_count()	Reads preemption nesting information
cond_resched()	Provides a voluntary rescheduling point

Important: Preemption control and locking are related but not identical. Different synchronization primitives have different effects on preemption.

Never sleep or call schedule() inside a region where preemption is disabled.
6.3 When Can Kernel Preemption Occur?

Kernel preemption can occur:

    When an interrupt handler exits and returning to kernel mode.
    When kernel code becomes preemptible again.
    When a task explicitly calls schedule().
    When a task blocks and invokes the scheduler.

7. Sleeping and Waking Up Processes

A task does not need to continuously execute on the CPU.

For example, a task waiting for an event or timer can enter a sleeping state.

When the required event occurs, the task becomes runnable again.
Task sleeping flow
text

             TASK RUNNING
                   |
                   v
             SLEEP REQUEST
                   |
                   v
          TASK_INTERRUPTIBLE
                   |
                   v
            TASK SLEEPING
                   |
                   v
             EVENT OCCURS
                   |
                   v
             WAKEUP EVENT
                   |
                   v
             TASK RUNNABLE
                   |
                   v
              SCHEDULER
                   |
                   v
              TASK RUNNING

Important APIs
Function	Purpose
schedule()	Invokes scheduler
schedule_timeout()	Sleeps for a specified timeout
schedule_timeout_interruptible()	Interruptible sleep with timeout
wake_up_process()	Wakes a specified task
wait_event_interruptible()	Waits for a condition
wait_event_interruptible_timeout()	Waits for a condition or timeout

The project uses sleeping and waiting mechanisms to demonstrate task-state transitions.
8. Linux Scheduling Policies

Linux provides scheduling policies for normal and real-time tasks.

The important policies are:
Policy	Description
SCHED_NORMAL	Normal time-sharing scheduling
SCHED_FIFO	Real-time first-in-first-out scheduling
SCHED_RR	Real-time round-robin scheduling
8.1 SCHED_NORMAL

This is the normal scheduling policy used by ordinary processes.

Modern Linux uses the fair scheduling class, which evolved from CFS and incorporates EEVDF scheduling in newer kernels.
8.2 SCHED_FIFO

FIFO is a real-time scheduling policy.

A task continues running until:

    It blocks.
    It voluntarily yields.
    A higher-priority task preempts it.

8.3 SCHED_RR

Round-robin scheduling is similar to FIFO.

The main difference is that tasks with the same real-time priority receive time slices.
text

              SCHED_RR
                 |
                 v
           REAL-TIME TASKS
                 |
          +------+------+
          |             |
          v             v
       TASK A         TASK B
          |             |
          v             v
       TIME SLICE    TIME SLICE
          |             |
          +------+------+
                 |
                 v
             REPEAT

Soft Real-Time vs Hard Real-Time

Linux real-time scheduling generally provides soft real-time behavior.
Soft Real-Time	Hard Real-Time
Attempts to meet deadlines	Guarantees specified deadlines under defined assumptions
Occasional deadline misses may occur	Deadline misses are unacceptable
Used in many general-purpose applications	Used in strict timing-critical systems

Linux does not guarantee that arbitrary applications will always meet their deadlines.
9. Process Priorities and Nice Values

Linux uses scheduling priorities to influence task selection.

For normal tasks, nice values typically range from -20 to +19.
Nice Value	Meaning
-20	Highest normal-task scheduling preference
0	Default
+19	Lowest normal-task scheduling preference

Real-time priorities are separate from nice values.

Typical real-time priority range:
text

Priority 99 = Highest
Priority  1 = Lowest

The actual supported range should be queried from the kernel.
Important APIs
API	Purpose
nice()	Changes the calling process's nice value
setpriority()	Sets process priority
getpriority()	Gets process priority
sched_setscheduler()	Changes scheduling policy
sched_getscheduler()	Gets scheduling policy
sched_setparam()	Sets scheduling parameters
sched_getparam()	Gets scheduling parameters
sched_get_priority_max()	Gets maximum priority
sched_get_priority_min()	Gets minimum priority
10. Yielding Processor Time

Sometimes a task voluntarily gives other runnable tasks an opportunity to execute.

This is called yielding.

Linux provides:
c

sched_yield();

for userspace applications.

Kernel code can use:
c

cond_resched();

cond_resched() provides a conditional rescheduling point when appropriate.
Yielding flow
text

          TASK A RUNNING
                 |
                 v
             YIELD CPU
                 |
                 v
             SCHEDULER
                 |
                 v
          SELECT ANOTHER TASK
                 |
                 v
          TASK B RUNNING

Yielding does not guarantee that a particular task will execute next.
11. Important Linux Scheduler APIs

This section provides a consolidated reference.
Function	Category	Description
schedule()	Scheduling	Invokes scheduler
context_switch()	Context switching	Switches between tasks
switch_mm()	Memory management	Handles memory context
switch_to()	Architecture	Switches processor context
need_resched()	Preemption	Checks rescheduling requirement
set_tsk_need_resched()	Preemption	Sets rescheduling flag
clear_tsk_need_resched()	Preemption	Clears rescheduling flag
preempt_disable()	Preemption	Disables preemption
preempt_enable()	Preemption	Enables preemption
preempt_count()	Preemption	Reads preemption accounting
cond_resched()	Scheduling	Conditional rescheduling
sched_yield()	Scheduling	Userspace yielding
yield()	Scheduling	Kernel yielding interface
schedule_timeout()	Scheduling	Sleeps with timeout
kthread_run()	Kernel threads	Creates and starts a kernel thread
kthread_stop()	Kernel threads	Requests kernel thread termination
current	Task management	References current task

Note that kernel-internal functions and userspace system calls are different interfaces. Not every function in this table is exported or available to ordinary modules.
12. Project Architecture

This project creates two kernel threads.

Both threads repeatedly:

    Execute a workload.
    Disable preemption temporarily.
    Re-enable preemption.
    Provide a conditional rescheduling point.
    Enter a sleeping state.
    Resume execution.

Architecture Diagram
text

                  KERNEL MODULE
                  scheduler_demo
                        |
             +----------+----------+
             |                     |
             v                     v
          WORKER 1              WORKER 2
             |                     |
             v                     v
       PREEMPTION              PREEMPTION
         CONTROL                 CONTROL
             |                     |
             v                     v
       COND_RESCHED()          COND_RESCHED()
             |                     |
             v                     v
         SLEEPING                SLEEPING
             |                     |
             v                     v
         WAKEUP                  WAKEUP
             |                     |
             +----------+----------+
                        |
                        v
                 LINUX SCHEDULER
                        |
                        v
                 CONTEXT SWITCHING

The kernel scheduler decides when each worker executes.

The module does not directly select which worker receives the CPU.
13. Project Structure
text

linux-scheduler-demo/
|
|-- scheduler_demo.c
|
|-- Makefile
|
|-- README.md
|

File descriptions
File	Description
scheduler_demo.c	Main kernel module
Makefile	Builds the kernel module
README.md	Project documentation
14. Requirements

Before compiling the project, make sure you have:

    Linux operating system.
    Linux kernel headers.
    GCC compiler.
    Make utility.
    Kernel module development tools.

For Ubuntu/Debian:
bash

sudo apt update

sudo apt install build-essential linux-headers-$(uname -r)

Check your kernel version:
bash

uname -r

Check the kernel build directory:
bash

ls /lib/modules/$(uname -r)/build

15. Compilation and Execution

Clone the repository:
bash

git clone <YOUR_REPOSITORY_URL>

cd linux-scheduler-demo

Compile:
bash

make

Insert the kernel module:
bash

sudo insmod scheduler_demo.ko

Check whether the module is loaded:
bash

lsmod | grep scheduler_demo

Monitor kernel logs:
bash

sudo dmesg -w

Unload the module:
bash

sudo rmmod scheduler_demo

Clean generated files:
bash

make clean

16. Understanding Kernel Logs

After inserting the module, you should see messages similar to:
text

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

The exact output order can vary because scheduling decisions are made dynamically.
What should you observe?

Worker creation

The kernel creates two kernel threads.

Preemption control

The workers temporarily disable and re-enable kernel preemption.

Rescheduling

The workers call cond_resched() to provide conditional scheduling opportunities.

Sleeping

The workers sleep using timeout-based scheduling APIs.

Waking

The workers become runnable again after their waits complete or their conditions are satisfied.

Context switching

The Linux scheduler handles switching between runnable tasks.
17. Testing Scheduling Policies

Scheduling policies can also be explored using userspace tools.

Linux provides the chrt command.

Check available scheduling policies:
bash

chrt -m

Run a program with FIFO scheduling:
bash

sudo chrt -f 50 ./your_program

Run a program with round-robin scheduling:
bash

sudo chrt -r 50 ./your_program

Run a program with a modified nice value:
bash

nice -n 10 ./your_program

Inspect an existing process:
bash

chrt -p PID

Replace PID with the actual process ID.

Real-time scheduling can affect system responsiveness. Use appropriate caution when experimenting.
18. Linux Kernel Source Code Exploration

To understand the actual scheduler implementation, explore the Linux kernel source tree.

Important source files:
File	Description
kernel/sched/core.c	Core scheduler implementation
kernel/sched/fair.c	Fair scheduling implementation
kernel/sched/rt.c	Real-time scheduling implementation
include/linux/sched.h	Task structures and scheduling declarations
include/linux/preempt.h	Preemption-related interfaces
include/linux/kthread.h	Kernel thread interfaces
arch/x86/include/asm/switch_to.h	Architecture-specific context switching
arch/x86/entry/	Architecture-specific kernel entry and exit code

You can inspect these files using:
bash

cd linux

less kernel/sched/core.c

less kernel/sched/fair.c

less kernel/sched/rt.c

Search for important functions:
bash

grep -n "context_switch" kernel/sched/core.c

grep -n "schedule" kernel/sched/core.c

grep -n "preempt" include/linux/preempt.h

grep -n "need_resched" include/linux/sched.h

For architecture-specific implementation details, inspect the appropriate architecture directory.
19. Important Notes

This project is an educational demonstration, not a replacement for the Linux scheduler.

Some important distinctions:

    context_switch(), switch_mm(), and switch_to() are internal scheduler implementation functions.
    need_resched() and related interfaces are internal scheduling mechanisms and should not be manipulated directly by an ordinary module.
    preempt_disable() prevents kernel preemption temporarily. It does not disable hardware interrupts.
    cond_resched() does not guarantee that another specific task will execute.
    Context switching is performed by the Linux scheduler, not manually by this module.
    Scheduling behavior depends on the kernel version, architecture, configuration, and workload.
    Modern Linux scheduling differs from older CFS implementations. Linux 6.6 introduced EEVDF scheduling for the fair scheduling class.
    The module uses kernel APIs that should be checked against the headers of the target kernel version.

20. Learning Outcomes

After completing this project, you should understand:

    How Linux schedules runnable tasks.
    How context switching works conceptually.
    How the kernel handles preemption.
    How preemption accounting works.
    What need_resched represents.
    How kernel threads are created.
    How tasks enter sleeping states.
    How sleeping tasks become runnable.
    How real-time scheduling differs from normal scheduling.
    How nice values influence normal scheduling.
    How voluntary rescheduling works.
    Where to find scheduler implementation details in the Linux kernel source tree.

Conclusion

Linux process scheduling is a complex subsystem responsible for managing CPU execution across multiple processes and kernel threads.

This project provides a practical introduction to its major concepts through a simple Linux kernel module.

By observing kernel logs and exploring the corresponding kernel source files, you can connect theoretical operating system concepts with their actual implementation.

The most important takeaway is that scheduling, preemption, sleeping, waking, and context switching are interconnected operations managed by the Linux kernel.
References

    Linux Kernel Documentation
    Linux Scheduler Documentation
    Linux Kernel Source Code
    Kernel Module Programming Guide
    sched(7) Linux Manual
    sched_setscheduler(2) Linux Manual
    sched_yield(2) Linux Manual

Project: Linux Scheduler Demonstration

Language: C

Platform: Linux Kernel

Category: Operating Systems / Linux Kernel Development / Process Scheduling

Purpose: Educational and experimental.

Suggested GitHub repository description:

An educational Linux kernel module demonstrating process scheduling, context switching, kernel preemption, sleeping and waking tasks, and real-time scheduling concepts using Linux kernel APIs.

Suggested repository topics:

linux-kernel kernel-module process-scheduling context-switching preemption operating-systems kernel-programming c-programming linux

One recommendation: Include scheduler_demo.c and Makefile in the repository alongside this README so someone cloning the project can immediately build and experiment with it.

