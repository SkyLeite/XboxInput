BUCK2 ?= ./bin/buck2
BUILD_DIR ?= build
TARGET ?= //:XboxInput?release+ppc64-ilp32
DEV_TARGET ?= //:XboxInput?ppc64-ilp32

.PHONY: all xex dev test clean

all: xex

xex:
	@set -e; mkdir -p "$(BUILD_DIR)"; \
	out=$$("$(BUCK2)" build '$(TARGET)' --show-simple-output); \
	out=$$(printf '%s\n' "$$out" | tail -n 1); \
	test -n "$$out" && test -f "$$out"; \
	cp -f "$$out" "$(BUILD_DIR)/XboxInput.xex"; \
	echo "Built $(BUILD_DIR)/XboxInput.xex"

dev:
	@set -e; mkdir -p "$(BUILD_DIR)"; \
	out=$$("$(BUCK2)" build '$(DEV_TARGET)' --show-simple-output); \
	out=$$(printf '%s\n' "$$out" | tail -n 1); \
	test -n "$$out" && test -f "$$out"; \
	cp -f "$$out" "$(BUILD_DIR)/XboxInput-dev.xex"; \
	echo "Built $(BUILD_DIR)/XboxInput-dev.xex"

test:
	@chmod +x scripts/test.sh
	@./scripts/test.sh

clean:
	rm -rf "$(BUILD_DIR)" tests/out
