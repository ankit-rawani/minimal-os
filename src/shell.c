/* shell.c — interactive command shell.
 *
 * Input arrives from two places: the PS/2 keyboard (IRQ1, buffered) and the
 * serial port (polled), so the same shell works in a QEMU window and over
 * `-serial stdio`. Commands operate on the kernel subsystems brought up during
 * boot. */

#include "shell.h"
#include "console.h"
#include "keyboard.h"
#include "serial.h"
#include "vga.h"
#include "pmm.h"
#include "kheap.h"
#include "timer.h"
#include "io.h"

#define LINE_MAX 128

static int str_eq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

/* Block until a character is available from the keyboard or serial line.
   ponytail: serial is polled on each timer wake (~10 ms), not IRQ-driven —
   fine for a console; wire IRQ4 if latency ever matters. */
static char read_char(void) {
    for (;;) {
        int c = keyboard_poll();
        if (c >= 0) return (char)c;
        c = serial_getc_nonblock();
        if (c >= 0) return (char)c;
        __asm__ volatile("sti; hlt");   /* wake on the next interrupt */
    }
}

/* Read one line into buf (NUL-terminated), echoing as we go and handling
   backspace. Accepts CR or LF as the line terminator. */
static void read_line(char *buf) {
    size_t len = 0;
    for (;;) {
        char c = read_char();

        if (c == '\n' || c == '\r') {
            kputc('\n');
            buf[len] = '\0';
            return;
        }
        if (c == '\b' || c == 0x7F) {   /* backspace or DEL */
            if (len > 0) {
                len--;
                kputs("\b \b");         /* erase the glyph on VGA and serial */
            }
            continue;
        }
        if (c >= ' ' && len < LINE_MAX - 1) {
            buf[len++] = c;
            kputc(c);
        }
    }
}

static void cmd_help(void) {
    kputs("available commands:\n"
          "  help    this list\n"
          "  clear   clear the screen\n"
          "  mem     physical frame and heap usage\n"
          "  uptime  time since boot\n"
          "  echo    print the rest of the line\n"
          "  reboot  reset the machine\n");
}

static void cmd_mem(void) {
    uint32_t total = pmm_total_frames();
    uint32_t used  = pmm_used_frames();
    kprintf("frames: %u/%u used, %u KiB free\n",
            used, total, (total - used) * (PMM_FRAME_SIZE / 1024));
    kprintf("heap:   %u bytes used\n", (uint32_t)kheap_used());
}

static void cmd_uptime(void) {
    uint32_t t = timer_ticks();      /* 100 Hz */
    kprintf("up %u.%02u s (%u ticks)\n", t / 100, t % 100, t);
}

static void cmd_reboot(void) {
    kputs("rebooting...\n");
    outb(0x64, 0xFE);                /* pulse the 8042 CPU reset line */
    for (;;)
        __asm__ volatile("hlt");     /* if that failed, just wait */
}

static void dispatch(char *line) {
    if (line[0] == '\0')
        return;
    if (str_eq(line, "help"))        cmd_help();
    else if (str_eq(line, "clear"))  vga_clear();
    else if (str_eq(line, "mem"))    cmd_mem();
    else if (str_eq(line, "uptime")) cmd_uptime();
    else if (str_eq(line, "reboot")) cmd_reboot();
    else if (line[0]=='e'&&line[1]=='c'&&line[2]=='h'&&line[3]=='o'&&
             (line[4]==' '||line[4]=='\0')) {
        kputs(line[4] == ' ' ? line + 5 : "");
        kputc('\n');
    }
    else
        kprintf("unknown command: %s (try 'help')\n", line);
}

void shell_run(void) {
    char line[LINE_MAX];
    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    kputs("\ninteractive shell ready. type 'help'.\n");
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);

    for (;;) {
        kputs("minimal-os> ");
        read_line(line);
        dispatch(line);
    }
}
