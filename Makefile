# minimal-os build.
#
# Builds a 32-bit freestanding multiboot kernel with the host GCC (no cross
# compiler needed) and boots it under QEMU via the multiboot `-kernel` path.

CC      := gcc
LD      := ld
SRCDIR  := src
BUILD   := build

# Freestanding: no host headers/libc, no PIC, no stack protector, our own entry.
CFLAGS  := -m32 -std=gnu11 -ffreestanding -nostdlib -fno-pic -fno-stack-protector \
           -fno-builtin -Wall -Wextra -Isrc -O2
ASFLAGS := -m32 -ffreestanding
LDFLAGS := -m elf_i386 -T linker.ld -nostdlib

CSRC    := $(wildcard $(SRCDIR)/*.c)
ASRC    := $(wildcard $(SRCDIR)/*.S)
OBJ     := $(patsubst $(SRCDIR)/%.c,$(BUILD)/%.o,$(CSRC)) \
           $(patsubst $(SRCDIR)/%.S,$(BUILD)/%.o,$(ASRC))

KERNEL  := $(BUILD)/minimal-os.bin

.PHONY: all clean run test

all: $(KERNEL)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: $(SRCDIR)/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: $(SRCDIR)/%.S | $(BUILD)
	$(CC) $(ASFLAGS) -c $< -o $@

$(KERNEL): $(OBJ) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJ)
	@echo "built $@"

# Interactive run: opens a QEMU window, serial mirrored to this terminal.
run: $(KERNEL)
	qemu-system-i386 -kernel $(KERNEL) -m 64M -serial stdio

# Headless boot test: run for a few seconds, capture serial, assert the kernel
# booted and the timer IRQ fired. Exits non-zero on failure.
test: $(KERNEL)
	./scripts/boot-test.sh

clean:
	rm -rf $(BUILD)
