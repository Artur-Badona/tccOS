#include "monitor.h"
#include "../drivers/screen.h"
#include <stdint.h>

#define MONITOR_ROWS 2

static int monitor_enabled = 0;

static void hex32_to_fixed(uint32_t val, char *buf) {
    const char hex[] = "0123456789ABCDEF";
    for (int i = 7; i >= 0; i--) {
        buf[i] = hex[val & 0xF];
        val >>= 4;
    }
    buf[8] = '\0';
}

static void draw_reg(char *label, uint32_t val, int col, int row) {
    char hex_buf[9];
    hex32_to_fixed(val, hex_buf);
    kprint_raw_at(label, col, row, WHITE_ON_BLUE);
    kprint_raw_at(hex_buf, col + 4, row, WHITE_ON_BLUE);
}

void reg_monitor_toggle() {
    monitor_enabled = !monitor_enabled;

    if (monitor_enabled) {
        set_top_margin(MONITOR_ROWS);
        clear_rows(0, MONITOR_ROWS - 1, WHITE_ON_BLUE);
        kprint("Monitor de registradores: ligado.\n");
    } else {
        set_top_margin(0);
        clear_rows(0, MONITOR_ROWS - 1, WHITE_ON_BLACK);
        kprint("Monitor de registradores: desligado.\n");
    }
}

void reg_monitor_update(registers_t *regs) {
    if (!monitor_enabled) return;

    draw_reg("EAX:", regs->eax,    1,  0);
    draw_reg("EBX:", regs->ebx,    16, 0);
    draw_reg("ECX:", regs->ecx,    31, 0);
    draw_reg("EDX:", regs->edx,    46, 0);
    draw_reg("EIP:", regs->eip,    61, 0);

    draw_reg("ESP:", regs->esp,    1,  1);
    draw_reg("EBP:", regs->ebp,    16, 1);
    draw_reg("ESI:", regs->esi,    31, 1);
    draw_reg("EDI:", regs->edi,    46, 1);
    draw_reg("EFL:", regs->eflags, 61, 1);
}
