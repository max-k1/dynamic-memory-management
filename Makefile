CFLAGS ?= -std=c11 -O2 -Wall -Wextra
BUILD_DIR := build
SOURCES := allocator.c freelist.c
HEADERS := allocator.h freelist.h

.PHONY: all check stress benchmark clean

all: $(BUILD_DIR)/basic $(BUILD_DIR)/threaded $(BUILD_DIR)/threaded-global \
     $(BUILD_DIR)/stress $(BUILD_DIR)/stress-global \
     $(BUILD_DIR)/bench-arena $(BUILD_DIR)/bench-global

check: $(BUILD_DIR)/basic $(BUILD_DIR)/threaded $(BUILD_DIR)/threaded-global
	$(BUILD_DIR)/basic
	$(BUILD_DIR)/threaded
	$(BUILD_DIR)/threaded-global

stress: $(BUILD_DIR)/stress $(BUILD_DIR)/stress-global
	$(BUILD_DIR)/stress
	$(BUILD_DIR)/stress-global

benchmark: $(BUILD_DIR)/bench-arena $(BUILD_DIR)/bench-global

$(BUILD_DIR)/basic: tests/basic_test.c
$(BUILD_DIR)/threaded $(BUILD_DIR)/threaded-global: threaded_allocator_test.c
$(BUILD_DIR)/stress $(BUILD_DIR)/stress-global: tests/allocation_stress_test.c
$(BUILD_DIR)/bench-arena $(BUILD_DIR)/bench-global: allocator_bench.c

$(BUILD_DIR)/threaded-global $(BUILD_DIR)/stress-global $(BUILD_DIR)/bench-global: CPPFLAGS += -DUSE_GLOBAL_LOCK

$(BUILD_DIR)/basic $(BUILD_DIR)/threaded $(BUILD_DIR)/threaded-global \
$(BUILD_DIR)/stress $(BUILD_DIR)/stress-global \
$(BUILD_DIR)/bench-arena $(BUILD_DIR)/bench-global: $(SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -pthread -I. $(LDFLAGS) -o $@ $(filter %.c,$^) $(LDLIBS)

$(BUILD_DIR):
	mkdir -p $@

clean:
	$(RM) -r $(BUILD_DIR)
