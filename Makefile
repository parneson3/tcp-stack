# TODO: Add an alias or something so that build is not included in the target but is still written to build dir
# Also sanitizers

MAKEFLAGS += --no-builtin-rules

BUILD_DIR := build
SRC_DIR := src
DEMO_DIR := demos
TEST_DIR := tests
LIB_TARGET := libstack.a

CC := gcc
CFLAGS := -std=gnu17 -Wextra -Wall -Werror -Wshadow -Wcast-align=strict -Wconversion -Wsign-conversion
CPPFLAGS := -Iinclude -MMD -MP

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(addprefix $(BUILD_DIR)/,$(patsubst %.c,%.o,$(SRCS)))
DEPS := $(OBJS:%.o=%.d)

TESTS := $(wildcard $(TEST_DIR)/*)

# Target exec and link
$(BUILD_DIR)/$(TEST_DIR)/%: $(BUILD_DIR)/$(TEST_DIR)/%.o $(BUILD_DIR)/$(LIB_TARGET)
	$(CC) -static -o $@ $^

$(BUILD_DIR)/$(DEMO_DIR)/%: $(BUILD_DIR)/$(DEMO_DIR)/%.o $(BUILD_DIR)/$(LIB_TARGET)
	$(CC) -static -o $@ $^

# Create library
$(BUILD_DIR)/$(LIB_TARGET): $(OBJS)
	ar rs $@ $^

# Compile files
$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

.PHONY: print clean
print: 
	@echo SRCS: $(SRCS)
	@echo OBJS: $(OBJS)
	@echo DEPS: $(DEPS)
	@echo TESTS_DIR: $(TESTS)
clean:
	rm -rf $(BUILD_DIR)

-include $(DEPS)
