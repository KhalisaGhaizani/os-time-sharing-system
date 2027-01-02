/*
 * demo_tasks.h - example tasks for demonstrating preemptive round-robin scheduling (T19).
 *
 * Each function matches scheduler.h's task_fn signature: void fn(void *arg).
 * The demo main() (T21) can include this header and register any combination
 * of these tasks with task_create().
 */
#ifndef DEMO_TASKS_H
#define DEMO_TASKS_H

#include "scheduler.h"

/*
 * Counts from 1 to N with a busy loop between prints (never yields).
 * arg: optional pointer to a positive int for N; pass NULL to use the default (5).
 */
void demo_task_counter(void *arg);

/*
 * Finishes early (3 short steps) so cleanup while other tasks still run is visible.
 * arg: unused (pass NULL).
 */
void demo_task_short(void *arg);

/*
 * Runs much longer (8 heavier steps) and keeps interleaving after short tasks exit.
 * arg: unused (pass NULL).
 */
void demo_task_long(void *arg);

/*
 * Pure CPU-bound loop that never calls task_yield(), proving SIGALRM preemption.
 * arg: unused (pass NULL).
 */
void demo_task_no_yield(void *arg);

/*
 * Voluntarily yields after each print (5 steps), useful for cooperative testing.
 * arg: unused (pass NULL).
 */
void demo_task_yielding(void *arg);

#endif /* DEMO_TASKS_H */
