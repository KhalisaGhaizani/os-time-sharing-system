/* Task creation and cleanup: each task has its own stack and saved context. */
#include <signal.h>
#include <stdlib.h>

#include "sched_internal.h"

/* Next id to hand out; only changed with SIGALRM blocked. */
static int next_id = 1;

/* First code a task runs; no args because makecontext only passes ints. */
static void task_entry(void)
{
    unblock_alarm(); /* started with SIGALRM blocked; allow preemption */

    task_t *self = current_task;
    self->fn(self->arg);

    block_alarm(); /* block first so no tick lands between DONE and leaving */
    self->state = TASK_DONE;
    setcontext(&sched_context); /* scheduler frees us */

    /* Only reached if setcontext failed, uc_link takes over. */
}

/* Allocate a task and prepare its context. Call with SIGALRM blocked. */
static task_t *task_alloc(task_fn fn, void *arg)
{
    task_t *t = malloc(sizeof *t);
    if (t == NULL)
        return NULL;

    t->stack = malloc(SCHED_STACK_SIZE);
    if (t->stack == NULL) {
        free(t);
        return NULL;
    }

    /* makecontext needs a context getcontext already filled in. */
    if (getcontext(&t->context) == -1) {
        free(t->stack);
        free(t);
        return NULL;
    }

    t->context.uc_stack.ss_sp    = t->stack;
    t->context.uc_stack.ss_size  = SCHED_STACK_SIZE;
    t->context.uc_stack.ss_flags = 0;
    t->context.uc_link           = &sched_context; /* fallback exit */

    /* The switch installs this mask, so no tick can land mid-switch. */
    sigaddset(&t->context.uc_sigmask, SIGALRM);

    makecontext(&t->context, task_entry, 0);

    t->fn    = fn;
    t->arg   = arg;
    t->state = TASK_READY;
    t->next  = NULL;

    return t;
}

task_t *task_create(task_fn fn, void *arg)
{
    if (fn == NULL)
        return NULL;

    /*
     * One section for everything: the queue and next_id++ aren't signal-safe,
     * and neither is malloc (the scheduler calls free while tasks are paused).
     */
    block_alarm();
    task_t *t = task_alloc(fn, arg);
    if (t != NULL) {
        t->id = next_id++;
        queue_enqueue(t);
    }
    unblock_alarm();

    return t;
}

/* Free a DONE task's stack, then struct. scheduler only, never while queued. */
void task_destroy(task_t *t)
{
    if (t == NULL)
        return;
    free(t->stack);
    free(t);
}
