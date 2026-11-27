CC = gcc
CFLAGS = -std=c11 -O2 -g -Wall -Wextra -Wpedantic -Werror
BUILD ?= build

.PHONY: all original contest invariants profile clean

all: $(BUILD)/dictionary

original: $(BUILD)/original $(BUILD)/original-contest

contest: $(BUILD)/contest

invariants: $(BUILD)/invariants-original $(BUILD)/invariants

profile: $(BUILD)/original-prof $(BUILD)/dictionary-prof

$(BUILD):
	mkdir -p "$@"

$(BUILD)/rbtree.o: rbtree.c rbtree.h | $(BUILD)
	$(CC) $(CFLAGS) -c rbtree.c -o "$@"

$(BUILD)/librbtree.a: $(BUILD)/rbtree.o
	$(AR) rcs "$@" "$<"

$(BUILD)/dictionary: main.c rbtree.h $(BUILD)/librbtree.a
	$(CC) $(CFLAGS) main.c "$(BUILD)/librbtree.a" -o "$@"

$(BUILD)/contest: contest.c | $(BUILD)
	$(CC) $(CFLAGS) contest.c -o "$@"

$(BUILD)/original: original/main.c original/rbtree.c original/rbtree.h | $(BUILD)
	$(CC) $(CFLAGS) original/main.c original/rbtree.c -o "$@"

$(BUILD)/original-contest: original/contest.c | $(BUILD)
	$(CC) $(CFLAGS) original/contest.c -o "$@"

$(BUILD)/invariants-original: tests/invariants.c original/rbtree.c original/rbtree.h | $(BUILD)
	$(CC) $(CFLAGS) -DORIGINAL -Ioriginal tests/invariants.c original/rbtree.c -o "$@"

$(BUILD)/invariants: tests/invariants.c rbtree.h $(BUILD)/librbtree.a
	$(CC) $(CFLAGS) -I. tests/invariants.c "$(BUILD)/librbtree.a" -o "$@"

$(BUILD)/original-prof: original/main.c original/rbtree.c original/rbtree.h | $(BUILD)
	$(CC) $(CFLAGS) -pg original/main.c original/rbtree.c -o "$@"

$(BUILD)/dictionary-prof: main.c rbtree.c rbtree.h | $(BUILD)
	$(CC) $(CFLAGS) -pg main.c rbtree.c -o "$@"

clean:
	rm -f "$(BUILD)/dictionary" "$(BUILD)/contest" "$(BUILD)/original" \
	    "$(BUILD)/original-contest" "$(BUILD)/invariants-original" "$(BUILD)/invariants" \
	    "$(BUILD)/original-prof" "$(BUILD)/dictionary-prof" \
	    "$(BUILD)/librbtree.a" "$(BUILD)/rbtree.o"
