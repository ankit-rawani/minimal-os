#!/usr/bin/env bash
# Headless boot test: run the kernel in QEMU with no display, capture the
# serial log, and assert the kernel reached its milestones and the timer IRQ
# fired. Returns 0 on success, 1 on failure.
set -u

KERNEL="build/minimal-os.bin"
LOG="$(mktemp)"

if [ ! -f "$KERNEL" ]; then
    echo "FAIL: $KERNEL not built"
    exit 1
fi

# -display none: no window. -serial file: capture the kernel's serial log.
# Kill QEMU after a few seconds; a correct kernel idles forever on HLT.
timeout 6 qemu-system-i386 -kernel "$KERNEL" -m 64M \
    -display none -serial "file:$LOG" >/dev/null 2>&1

echo "----- serial output -----"
cat "$LOG"
echo "-------------------------"

fail=0
check() {
    if grep -qF "$1" "$LOG"; then
        echo "PASS: $2"
    else
        echo "FAIL: $2"
        fail=1
    fi
}

check "multiboot magic verified"        "multiboot handoff"
check "flat segments loaded"            "GDT loaded"
check "256 gates installed"             "IDT installed"
check "frames total"                    "physical memory manager initialised"
check "paging] enabled"                 "paging enabled"
check "heap-ok"                          "kernel heap allocation"
check "IRQ0 fired"                       "timer interrupt firing"
check "boot complete"                    "reached idle with timer ticks"

rm -f "$LOG"
[ "$fail" -eq 0 ] && echo "ALL CHECKS PASSED" || echo "SOME CHECKS FAILED"
exit "$fail"
