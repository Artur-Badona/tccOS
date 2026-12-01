#include "stepper.h"
#include "monitor.h"
#include "../cpu/isr.h"
#include "../cpu/ports.h"
#include "../drivers/screen.h"
#include <stdint.h>

#define TF_FLAG        0x100
#define SC_ENTER       0x1C
#define SC_SPACE       0x39
#define SC_C           0x2E

static int step_mode = 0;
static volatile int step_active = 0;
static volatile int step_pause_depth = 0;
static uint32_t step_count = 0;
static int prev_margin = 0;

static void hex32_to_fixed(uint32_t val, char *buf) {
    const char hex[] = "0123456789ABCDEF";
    for (int i = 7; i >= 0; i--) {
        buf[i] = hex[val & 0xF];
        val >>= 4;
    }
    buf[8] = '\0';
}

static void hex8_to_fixed(uint8_t val, char *buf) {
    const char hex[] = "0123456789ABCDEF";
    buf[0] = hex[(val >> 4) & 0xF];
    buf[1] = hex[val & 0xF];
    buf[2] = '\0';
}

static void dec5_to_fixed(uint32_t val, char *buf) {
    for (int i = 4; i >= 0; i--) {
        buf[i] = '0' + (val % 10);
        val /= 10;
    }
    buf[5] = '\0';
}

static int get_step_row() {
    return reg_monitor_is_enabled() ? 2 : 0;
}

static void step_draw_idle() {
    int row = get_step_row();
    clear_rows(row, row, WHITE_ON_RED);
    kprint_raw_at(" MODO PASSO ATIVO | Aguardando comando (ENTER/ESP: Passo, C: Continuar)", 0, row, WHITE_ON_RED);
}

static void step_draw_active(registers_t *r) {
    int row = get_step_row();
    char cnt[6], eip[9], b0[3], b1[3], b2[3], b3[3];
    uint8_t *code = (uint8_t *)r->eip;

    dec5_to_fixed(step_count, cnt);
    hex32_to_fixed(r->eip, eip);
    hex8_to_fixed(code[0], b0);
    hex8_to_fixed(code[1], b1);
    hex8_to_fixed(code[2], b2);
    hex8_to_fixed(code[3], b3);

    clear_rows(row, row, WHITE_ON_RED);
    kprint_raw_at(" PASSO #", 0, row, WHITE_ON_RED);
    kprint_raw_at(cnt, 8, row, WHITE_ON_RED);
    kprint_raw_at(" | EIP:", 13, row, WHITE_ON_RED);
    kprint_raw_at(eip, 20, row, WHITE_ON_RED);
    kprint_raw_at(" | OP:", 28, row, WHITE_ON_RED);
    kprint_raw_at(b0, 34, row, WHITE_ON_RED);
    kprint_raw_at(b1, 37, row, WHITE_ON_RED);
    kprint_raw_at(b2, 40, row, WHITE_ON_RED);
    kprint_raw_at(b3, 43, row, WHITE_ON_RED);
    kprint_raw_at(" | [ENTER/ESP] Passo [C] Cont", 45, row, WHITE_ON_RED);
}

static void step_handler(registers_t *r) {
    if (!step_active) {
        r->eflags &= ~TF_FLAG;
        return;
    }

    if (step_pause_depth > 0) {
        return;
    }

    step_count++;

    reg_monitor_update(r);
    step_draw_active(r);

    while (1) {
        if (port_byte_in(0x64) & 0x01) {
            uint8_t sc = port_byte_in(0x60);

            if (sc == SC_ENTER || sc == SC_SPACE) {
                break;
            }
            if (sc == SC_C) {
                r->eflags &= ~TF_FLAG;
                step_active = 0;
                step_draw_idle();
                break;
            }
        }
    }
}

void init_stepper() {
    register_interrupt_handler(1, step_handler);
}

void step_sync_ui() {
    int reg_on = reg_monitor_is_enabled();
    int margin = (reg_on ? 2 : 0) + (step_mode ? 1 : 0);

    if (margin < prev_margin) {
        clear_rows(margin, prev_margin - 1, WHITE_ON_BLACK);
    }
    prev_margin = margin;

    set_top_margin(margin);

    if (reg_on) {
        clear_rows(0, 1, WHITE_ON_BLUE);
    }
    if (step_mode) {
        step_draw_idle();
    }
}

void step_toggle() {
    step_mode = !step_mode;
    step_sync_ui();

    if (step_mode) {
        kprint("Modo passo a passo ATIVADO.\n");
    } else {
        kprint("Modo passo a passo DESATIVADO.\n");
    }
}

int step_is_enabled() {
    return step_mode;
}

void step_begin() {
    step_count = 0;
    step_pause_depth = 0;
    step_active = 1;

    asm volatile(
        "pushfl\n\t"
        "orl $0x100, (%%esp)\n\t"
        "popfl\n\t"
        ::: "cc"
    );
}

void step_end() {
    step_active = 0;

    asm volatile(
        "pushfl\n\t"
        "andl $~0x100, (%%esp)\n\t"
        "popfl\n\t"
        ::: "cc"
    );

    if (step_mode) {
        step_draw_idle();
    }
}

void step_pause() {
    step_pause_depth++;
}

void step_resume() {
    if (step_pause_depth > 0) {
        step_pause_depth--;
    }
}
