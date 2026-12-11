/*
 * sched_internal.h - functions the scheduler's modules call on each other.
 *
 * Only files in src/ include this. Demo tasks and test programs use
 * scheduler.h instead. The task number next to each group says who owns it.
 */
#ifndef SCHED_INTERNAL_H
#define SCHED_INTERNAL_H

#include "scheduler.h"

/* ---- Ready queue: src/queue.c (T12) ------------------------------------
 * First in, first out. Links tasks through task_t.next, so it never mallocs.
 * Not signal-safe by itself: callers must block SIGALRM around it (T17).
 */
void    queue_enqueue(task_t *t);  /* add t at the back                 */
task_t *queue_dequeue(void);       /* remove from the front, NULL if empty */
int     queue_is_empty(void);      /* 1 if empty, 0 otherwise           */

/* ---- Signal masking: src/signals.c (T09) -------------------------------
 * Turn delivery of SIGALRM off and back on. A tick that arrives while
 * blocked is delivered when unblock_alarm() is called.
 */
void block_alarm(void);
void unblock_alarm(void);

/* ---- Timer: src/timer.c (T08) -------------------------------------------
 * timer_install_handler: register handler for SIGALRM with sigaction().
 * timer_start: fire SIGALRM every quantum_ms milliseconds (setitimer).
 * timer_stop: stop the timer.
 * The first two return 0 on success, -1 on error.
 */
int  timer_install_handler(void (*handler)(int));
int  timer_start(int quantum_ms);
void timer_stop(void);

/* ---- Task lifecycle: src/task.c (T10, T11) ------------------------------
 * task_destroy: free a finished task's stack and struct. Called only by
 * the scheduler, never by the task itself.
 */
void task_destroy(task_t *t);

/* ---- Scheduler core: src/scheduler.c (T14, T15, T16) --------------------
 * sched_context: the scheduler loop's saved context; tasks switch back here.
 * current_task:  the task on the CPU now, NULL while the scheduler runs.
 * sched_alarm_handler: the SIGALRM handler (T16), installed via timer.c.
 */
extern ucontext_t sched_context;
extern task_t    *current_task;
void sched_alarm_handler(int sig);

#endif /* SCHED_INTERNAL_H */
