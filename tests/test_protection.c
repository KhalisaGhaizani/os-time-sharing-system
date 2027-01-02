/*
 * test_protection.c - queue and task state stay correct under preemption (T17).
 *
 * T16 is not written yet, so this test installs its own minimal preempting
 * handler and a very fast timer. Tasks create more tasks and yield while ticks
 * arrive. It can catch a race but cannot prove that none is left.
 */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <sys/time.h>

#include "sched_internal.h"

#define ROUNDS   20
#define SPAWNERS 8
#define CHILDREN 100
#define TICK_US  50
#define TOTAL    (SPAWNERS * CHILDREN)
#define CPU_LIMIT_S 120 /* a broken queue can loop forever */

static volatile sig_atomic_t preemptions;
static volatile sig_atomic_t bad_state; /* tick saw an inconsistent task    */
static volatile sig_atomic_t bad_mask;  /* SIGALRM left blocked in a task   */

static int child_runs[TOTAL]; /* one slot per child, so no sharing */
static int child_ids[TOTAL];
static int create_failures[SPAWNERS];
static int failures;

#define CHECK(cond)                                                         \
    do {                                                                    \
        if (!(cond)) {                                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                     \
        }                                                                   \
    } while (0)

static int alarm_is_blocked(void)
{
    sigset_t now;

    sigprocmask(SIG_BLOCK, NULL, &now);
    return sigismember(&now, SIGALRM);
}

/* Stand-in for sched_alarm_handler (T16). */
static void preempt(int sig)
{
    int saved_errno = errno;
    task_t *t = current_task;

    (void)sig;
    if (t != NULL) {
        /* An interrupted task must be RUNNING, with no queue link left. */
        if (t->state != TASK_RUNNING || t->next != NULL)
            bad_state = 1;
        preemptions++;
        swapcontext(&t->context, &sched_context);
    }
    errno = saved_errno;
}

static void set_timer(long us)
{
    struct itimerval tv = {0};

    tv.it_interval.tv_usec = us;
    tv.it_value = tv.it_interval;
    setitimer(ITIMER_REAL, &tv, NULL);
}

static void child(void *arg)
{
    int slot = (int)(size_t)arg;

    child_runs[slot]++;
    child_ids[slot] = task_current_id();
}

static void spawner(void *arg)
{
    int s = (int)(size_t)arg;

    for (int i = 0; i < CHILDREN; i++) {
        if (task_create(child, (void *)(size_t)(s * CHILDREN + i)) == NULL)
            create_failures[s]++;
        if (alarm_is_blocked())
            bad_mask = 1;
        if (i % 10 == s) {
            task_yield();
            if (alarm_is_blocked())
                bad_mask = 1;
        }
    }
}

int main(void)
{
    static char seen[ROUNDS * SPAWNERS * (CHILDREN + 1) + 1];
    int max_id = ROUNDS * SPAWNERS * (CHILDREN + 1);

    /* ITIMER_PROF sends SIGPROF, which ends the process. ITIMER_REAL is taken. */
    struct itimerval limit = {0};
    limit.it_value.tv_sec = CPU_LIMIT_S;
    CHECK(setitimer(ITIMER_PROF, &limit, NULL) == 0);

    CHECK(sched_init(1) == 0);
    CHECK(timer_install_handler(preempt) == 0);
    set_timer(TICK_US);

    for (int r = 0; r < ROUNDS && !failures; r++) {
        for (int i = 0; i < TOTAL; i++)
            child_runs[i] = child_ids[i] = 0;

        for (int s = 0; s < SPAWNERS; s++)
            CHECK(task_create(spawner, (void *)(size_t)s) != NULL);

        sched_run();

        CHECK(queue_is_empty());
        CHECK(!alarm_is_blocked());
        CHECK(task_current_id() == -1);
        for (int s = 0; s < SPAWNERS; s++)
            CHECK(create_failures[s] == 0);
        for (int i = 0; i < TOTAL; i++) {
            int id = child_ids[i];

            CHECK(child_runs[i] == 1);
            CHECK(id > 0 && id <= max_id && !seen[id]);
            if (id > 0 && id <= max_id)
                seen[id] = 1;
        }
    }

    set_timer(0);
    CHECK(preemptions > 0);
    CHECK(!bad_state);
    CHECK(!bad_mask);

    printf("test_protection: %d preemptions\n", (int)preemptions);
    if (failures) {
        fprintf(stderr, "test_protection: %d check(s) failed\n", failures);
        return 1;
    }
    printf("test_protection: all checks passed\n");
    return 0;
}
