# Bare-metal MPS2 AN385 (Cortex-M3) environment probe.
#
#   make          build firmware.elf
#   make run      build and run it under QEMU
#   make clean    remove build products
#
# Requirements: Arm GNU Toolchain (arm-none-eabi-gcc) and QEMU
# (qemu-system-arm) in PATH, GNU make.

CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
SIZE    := $(CROSS)size
QEMU    ?= qemu-system-arm

BUILD   := build
ELF     := firmware.elf
MAP     := firmware.map

CFLAGS  := -mcpu=cortex-m3 -mthumb -mabi=aapcs -O2 -g3 -gdwarf-4 \
           -ffreestanding -fno-builtin -fno-common -fno-exceptions \
           -fno-unwind-tables -fno-asynchronous-unwind-tables \
           -Wall -Wextra -Wshadow -Wundef \
           -MMD -MP -Iinclude
LDFLAGS := -T linker.ld -nostdlib -nostartfiles -Wl,--gc-sections \
           -Wl,-Map=$(MAP),--cref
LDLIBS  := -lgcc

C_SRCS  := $(wildcard src/*.c)
S_SRCS  := $(wildcard src/*.S)
OBJS    := $(patsubst src/%.c,$(BUILD)/%.o,$(C_SRCS)) \
           $(patsubst src/%.S,$(BUILD)/%.o,$(S_SRCS))
DEPS    := $(OBJS:.o=.d)

ifeq ($(OS),Windows_NT)
MKDIR_BUILD = @if not exist "$(BUILD)" mkdir "$(BUILD)"
CLEAN_BUILD = @if exist "$(BUILD)" rmdir /s /q "$(BUILD)"
CLEAN_FILES = @if exist "$(ELF)" del /q "$(ELF)"
CLEAN_MAP   = @if exist "$(MAP)" del /q "$(MAP)"
else
MKDIR_BUILD = @mkdir -p "$(BUILD)"
CLEAN_BUILD = @rm -rf "$(BUILD)"
CLEAN_FILES = @rm -f "$(ELF)"
CLEAN_MAP   = @rm -f "$(MAP)"
endif

.PHONY: all run clean size

all: $(ELF)

$(BUILD):
	$(MKDIR_BUILD)

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: src/%.S | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJS) linker.ld
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@
	$(SIZE) $@

size: $(ELF)
	$(SIZE) $(ELF)

run: $(ELF)
	$(QEMU) -M mps2-an385 -cpu cortex-m3 \
	        -display none -monitor none -serial stdio \
	        -kernel $(ELF) -no-reboot

clean:
	$(CLEAN_BUILD)
	$(CLEAN_FILES)
	$(CLEAN_MAP)

-include $(DEPS)
