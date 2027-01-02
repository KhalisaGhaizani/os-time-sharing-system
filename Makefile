# Makefile for the user-level round-robin scheduler.
#
#   make             build everything that exists so far
#   make check       check that the headers compile on their own
#   make test        build and run every tests/test_*.c
#   make test-queue  build and run tests/test_queue.c (works for any test name)
#   make run         build and run the demo program
#   make clean       delete everything that was built
#
# New files are picked up automatically: put scheduler code in src/,
# test programs in tests/test_<name>.c, and the demo program in demo/.

CC      := gcc
CFLAGS  := -std=c11 -D_XOPEN_SOURCE=700 -Wall -Wextra -g -Iinclude
LDFLAGS :=

BUILD   := build

SRC     := $(wildcard src/*.c)
OBJ     := $(patsubst src/%.c,$(BUILD)/%.o,$(SRC))
LIB     := $(BUILD)/libsched.a

DEMO_SRC := $(wildcard demo/*.c)
DEMO     := $(BUILD)/demo

TEST_SRC := $(wildcard tests/test_*.c)
TESTS    := $(patsubst tests/%.c,$(BUILD)/%,$(TEST_SRC))

HEADERS := $(wildcard include/*.h)

# Only build what has source files yet, so `make` works from day one.
ALL := check
ifneq ($(SRC),)
ALL += $(LIB)
endif
ifneq ($(wildcard demo/main.c),)
ALL += $(DEMO)
endif
ALL += $(TESTS)

.PHONY: all check test run clean
all: $(ALL)

# Compile both headers on their own: fails if scheduler.h or
# sched_internal.h has a syntax error or a missing include.
check:
	@printf '#include "scheduler.h"\n#include "sched_internal.h"\nint main(void){return 0;}\n' \
		| $(CC) $(CFLAGS) -x c -fsyntax-only -
	@echo "headers OK"

$(BUILD):
	mkdir -p $(BUILD)

# Every .o is rebuilt when any header changes.
$(BUILD)/%.o: src/%.c $(HEADERS) | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(LIB): $(OBJ)
	ar rcs $@ $^

$(DEMO): $(DEMO_SRC) $(LIB) $(HEADERS) | $(BUILD)
	$(CC) $(CFLAGS) $(DEMO_SRC) $(LIB) $(LDFLAGS) -o $@

# A test links against the library if there is one; a test that needs
# nothing from src/ (or tests a file on its own) still builds before that.
$(BUILD)/test_%: tests/test_%.c $(if $(SRC),$(LIB)) $(HEADERS) | $(BUILD)
	$(CC) $(CFLAGS) $< $(if $(SRC),$(LIB)) $(LDFLAGS) -o $@

test-%: $(BUILD)/test_%
	./$<

test: $(TESTS)
	@for t in $(TESTS); do echo "== $$t"; ./$$t || exit 1; done

run: $(DEMO)
	./$(DEMO)

clean:
	rm -rf $(BUILD)
