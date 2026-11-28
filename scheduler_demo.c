
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/delay.h>
#include <linux/preempt.h>
#include <linux/jiffies.h>
#include <linux/wait.h>

/* Kernel thread references */
static struct task_struct *thread1;
static struct task_struct *thread2;

/* Shared wait queue */
static DECLARE_WAIT_QUEUE_HEAD(scheduler_wait);

/* -------------------------------------------------
 * Demonstrate preemption-disabled critical section
 * ------------------------------------------------- */
static void demonstrate_preemption(void)
{
    unsigned long i;

    pr_info("SCHED: Disabling preemption\n");

    preempt_disable();

    /*
     * Preemption is disabled here.
     * Keep this section short.
     * Never sleep or call schedule() here.
     */
    for (i = 0; i < 1000000; i++)
        cpu_relax();

    preempt_enable();

    pr_info("SCHED: Preemption enabled again\n");

    /*
     * Give the scheduler an opportunity to reschedule.
     */
    cond_resched();
}

/* -------------------------------------------------
 * Demonstrate voluntary context switching
 * ------------------------------------------------- */
static void demonstrate_voluntary_switch(void)
{
    pr_info("SCHED: Task %s is yielding execution\n",
            current->comm);

    /*
     * Explicitly allow other runnable tasks to execute.
     */
    cond_resched();
}

/* -------------------------------------------------
 * Demonstrate sleeping and waking
 * ------------------------------------------------- */
static void demonstrate_sleep(void)
{
    pr_info("SCHED: Task %s going to sleep\n",
            current->comm);

    /*
     * Sets task state to interruptible sleep.
     * Calls the scheduler internally.
     */
    schedule_timeout_interruptible(
        msecs_to_jiffies(1000)
    );

    pr_info("SCHED: Task %s resumed execution\n",
            current->comm);
}

/* -------------------------------------------------
 * Kernel thread 1
 * ------------------------------------------------- */
static int worker_one(void *data)
{
    int count = 0;

    pr_info("SCHED: Worker 1 started\n");

    while (!kthread_should_stop()) {

        pr_info("SCHED: Worker 1 running: %d\n",
                count++);

        demonstrate_preemption();

        demonstrate_voluntary_switch();

        demonstrate_sleep();

        wait_event_interruptible_timeout(
            scheduler_wait,
            kthread_should_stop(),
            msecs_to_jiffies(500)
        );
    }

    pr_info("SCHED: Worker 1 stopping\n");

    return 0;
}

/* -------------------------------------------------
 * Kernel thread 2
 * ------------------------------------------------- */
static int worker_two(void *data)
{
    int count = 0;

    pr_info("SCHED: Worker 2 started\n");

    while (!kthread_should_stop()) {

        pr_info("SCHED: Worker 2 running: %d\n",
                count++);

        demonstrate_preemption();

        demonstrate_voluntary_switch();

        demonstrate_sleep();

        wait_event_interruptible_timeout(
            scheduler_wait,
            kthread_should_stop(),
            msecs_to_jiffies(500)
        );
    }

    pr_info("SCHED: Worker 2 stopping\n");

    return 0;
}

/* -------------------------------------------------
 * Module initialization
 * ------------------------------------------------- */
static int __init scheduler_demo_init(void)
{
    pr_info("====================================\n");
    pr_info("Linux Scheduler Demonstration\n");
    pr_info("====================================\n");

    /* Create first kernel thread */
    thread1 = kthread_run(
        worker_one,
        NULL,
        "scheduler_worker_1"
    );

    if (IS_ERR(thread1)) {
        pr_err("SCHED: Cannot create worker 1\n");
        return PTR_ERR(thread1);
    }

    /* Create second kernel thread */
    thread2 = kthread_run(
        worker_two,
        NULL,
        "scheduler_worker_2"
    );

    if (IS_ERR(thread2)) {
        int error = PTR_ERR(thread2);

        kthread_stop(thread1);
        thread1 = NULL;

        pr_err("SCHED: Cannot create worker 2\n");

        return error;
    }

    pr_info("SCHED: Both workers created successfully\n");

    return 0;
}

/* -------------------------------------------------
 * Module cleanup
 * ------------------------------------------------- */
static void __exit scheduler_demo_exit(void)
{
    pr_info("SCHED: Stopping scheduler workers\n");

    if (thread1)
        kthread_stop(thread1);

    if (thread2)
        kthread_stop(thread2);

    pr_info("SCHED: Module unloaded\n");
}

module_init(scheduler_demo_init);
module_exit(scheduler_demo_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Scheduler Learning Project");
MODULE_DESCRIPTION("Linux Process Scheduling and Preemption Demonstration");
MODULE_VERSION("1.0");
