/*
 * scheduler.h - public interface of the user-level round-robin scheduler.
 *
 * This is the only header a program that USES the scheduler needs
 * (the demo tasks and test programs). Functions the modules call on
 * each other live in sched_internal.h.
 *
 * Changing anything in here affects everyone: agree it with the team first.
 */
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stddef.h>   /* NULL, size_t */
#include <ucontext.h>

/* Size of each task's private stack, in bytes. */
#define SCHED_STACK_SIZE (64 * 1024)

/* Life cycle of a task. */
typedef enum {
    TASK_READY,   /* waiting in the ready queue for its turn      */
    TASK_RUNNING, /* currently on the CPU                         */
    TASK_DONE     /* its function returned; waiting to be freed   */
} task_state_t;

/* Signature of a task's function: takes one pointer argument, returns nothing. */
typedef void (*task_fn)(void *arg);

/*
 * Task control block (TCB): everything the scheduler knows about one task.
 * Modules may read these fields; only the owning module should change them.
 */
typedef struct task {
    int          id;      /* unique, assigned by task_create (T10)            */
    task_state_t state;   /* see task_state_t                                 */
    ucontext_t   context; /* saved registers and stack pointer while paused   */
    void        *stack;   /* malloc'd stack, freed by the scheduler (T11)     */
    task_fn      fn;      /* function the task runs                           */
    void        *arg;     /* argument passed to fn                            */
    struct task *next;    /* link to the next task in the ready queue (T12)   */
} task_t;

/*
 * Set up the scheduler. quantum_ms is the time slice each task gets
 * before it is preempted. Call once, before anything else.
 * Returns 0 on success, -1 on error.
 */
int sched_init(int quantum_ms);

/*
 * Create a task that will run fn(arg), and put it in the ready queue.
 * It does not run until sched_run() is called.
 * Returns the new task, or NULL if memory could not be allocated.
 */
task_t *task_create(task_fn fn, void *arg);

/*
 * Run every task round-robin until all of them have finished,
 * then return to the caller.
 */
void sched_run(void);

/* Give up the rest of the current task's time slice. Call only from inside a task. */
void task_yield(void);

/* Id of the task that is running now, or -1 when called outside a task. */
int task_current_id(void);

#endif /* SCHEDULER_H */
