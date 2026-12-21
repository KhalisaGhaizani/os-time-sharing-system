/*
 * demo_tasks.c - example tasks for the round-robin scheduler demo (T19).
 *
 * Uses busy loops instead of sleep() (which would pause the whole process and
 * interfere with SIGALRM) and formats lines into a stack buffer written via
 * POSIX write() so printing stays async-signal-safe (see T18).
 */
#include "demo_tasks.h"

#include <errno.h>
#include <stddef.h>
#include <unistd.h>

/* Busy-loop iteration counts; tune if the target machine is much faster/slower. */
#define DEMO_BUSY_SHORT   5000000UL
#define DEMO_BUSY_MEDIUM 15000000UL
#define DEMO_BUSY_LONG   30000000UL

#define DEMO_COUNTER_DEFAULT 5
#define DEMO_SHORT_STEPS     3
#define DEMO_LONG_STEPS      8
#define DEMO_NO_YIELD_STEPS  6
#define DEMO_YIELD_STEPS     5

/* Burn CPU time without calling sleep(). volatile keeps gcc from optimizing it out. */
static void busy_wait(unsigned long iterations) {
    for (volatile unsigned long i = 0; i < iterations; i++) {
        /* intentional busy loop */
    }
}

/* Write the entire buffer using async-signal-safe write(), retrying on EINTR. */
static void write_all(const char *buf, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = write(STDOUT_FILENO, buf + sent, len - sent);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }
        sent += (size_t)n;
    }
}

static size_t append_str(char *buf, size_t cap, size_t pos, const char *s) {
    while (*s != '\0' && pos < cap) {
        buf[pos++] = *s++;
    }
    return pos;
}

static size_t append_int(char *buf, size_t cap, size_t pos, int value) {
    char digits[24];
    size_t count = 0;
    unsigned long mag;

    if (value < 0) {
        if (pos < cap) {
            buf[pos++] = '-';
        }
        mag = (unsigned long)(-(long)value);
    } else {
        mag = (unsigned long)value;
    }

    if (mag == 0) {
        digits[count++] = '0';
    } else {
        while (mag > 0 && count < sizeof(digits)) {
            digits[count++] = (char)('0' + (mag % 10UL));
            mag /= 10UL;
        }
    }

    while (count > 0 && pos < cap) {
        buf[pos++] = digits[--count];
    }
    return pos;
}

/* Emit "[task <id>] <label>: <msg>\n" in a single write() call. */
static void log_msg(const char *label, const char *msg) {
    char buf[128];
    size_t pos = 0;

    pos = append_str(buf, sizeof(buf), pos, "[task ");
    pos = append_int(buf, sizeof(buf), pos, task_current_id());
    pos = append_str(buf, sizeof(buf), pos, "] ");
    pos = append_str(buf, sizeof(buf), pos, label);
    pos = append_str(buf, sizeof(buf), pos, ": ");
    pos = append_str(buf, sizeof(buf), pos, msg);
    pos = append_str(buf, sizeof(buf), pos, "\n");

    write_all(buf, pos);
}

/* Emit "[task <id>] <label>: step <step>/<total>\n" in a single write() call. */
static void log_step(const char *label, int step, int total) {
    char buf[128];
    size_t pos = 0;

    pos = append_str(buf, sizeof(buf), pos, "[task ");
    pos = append_int(buf, sizeof(buf), pos, task_current_id());
    pos = append_str(buf, sizeof(buf), pos, "] ");
    pos = append_str(buf, sizeof(buf), pos, label);
    pos = append_str(buf, sizeof(buf), pos, ": step ");
    pos = append_int(buf, sizeof(buf), pos, step);
    pos = append_str(buf, sizeof(buf), pos, "/");
    pos = append_int(buf, sizeof(buf), pos, total);
    pos = append_str(buf, sizeof(buf), pos, "\n");

    write_all(buf, pos);
}

void demo_task_counter(void *arg) {
    int limit = DEMO_COUNTER_DEFAULT;
    if (arg != NULL) {
        int requested = *(const int *)arg;
        if (requested > 0) {
            limit = requested;
        }
    }

    log_msg("counter", "start");
    for (int i = 1; i <= limit; i++) {
        busy_wait(DEMO_BUSY_MEDIUM);
        log_step("counter", i, limit);
    }
    log_msg("counter", "done");
}

void demo_task_short(void *arg) {
    (void)arg;

    log_msg("short", "start");
    for (int i = 1; i <= DEMO_SHORT_STEPS; i++) {
        busy_wait(DEMO_BUSY_SHORT);
        log_step("short", i, DEMO_SHORT_STEPS);
    }
    log_msg("short", "done (finished early)");
}

void demo_task_long(void *arg) {
    (void)arg;

    log_msg("long", "start");
    for (int i = 1; i <= DEMO_LONG_STEPS; i++) {
        busy_wait(DEMO_BUSY_LONG);
        log_step("long", i, DEMO_LONG_STEPS);
    }
    log_msg("long", "done");
}

void demo_task_no_yield(void *arg) {
    (void)arg;

    log_msg("no_yield", "start (never yields; relies on SIGALRM preemption)");
    for (int i = 1; i <= DEMO_NO_YIELD_STEPS; i++) {
        busy_wait(DEMO_BUSY_MEDIUM);
        log_step("no_yield", i, DEMO_NO_YIELD_STEPS);
    }
    log_msg("no_yield", "done");
}

void demo_task_yielding(void *arg) {
    (void)arg;

    log_msg("yielding", "start");
    for (int i = 1; i <= DEMO_YIELD_STEPS; i++) {
        busy_wait(DEMO_BUSY_SHORT);
        log_step("yielding", i, DEMO_YIELD_STEPS);
        task_yield();
    }
    log_msg("yielding", "done");
}
