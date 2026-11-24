#include "keyboard.h"
#include "../cpu/ports.h"
#include "../cpu/isr.h"
#include "screen.h"
#include "../libc/string.h"
#include "../libc/function.h"
#include "../kernel/kernel.h"
#include <stdint.h>

#define BACKSPACE   0x0E
#define ENTER       0x1C
#define LSHIFT_DOWN 0x2A
#define RSHIFT_DOWN 0x36
#define LSHIFT_UP   0xAA
#define RSHIFT_UP   0xB6
#define SC_MAX      0x7E

static char key_buffer[256];
static int shift_pressed = 0;

static const char abnt2_lower[SC_MAX + 1] = {
    [0x02] = '1', [0x03] = '2', [0x04] = '3', [0x05] = '4', [0x06] = '5',
    [0x07] = '6', [0x08] = '7', [0x09] = '8', [0x0A] = '9', [0x0B] = '0',
    [0x0C] = '-', [0x0D] = '=',

    [0x10] = 'Q', [0x11] = 'W', [0x12] = 'E', [0x13] = 'R', [0x14] = 'T',
    [0x15] = 'Y', [0x16] = 'U', [0x17] = 'I', [0x18] = 'O', [0x19] = 'P',
    [0x1A] = '\'', [0x1B] = '[',

    [0x1E] = 'A', [0x1F] = 'S', [0x20] = 'D', [0x21] = 'F', [0x22] = 'G',
    [0x23] = 'H', [0x24] = 'J', [0x25] = 'K', [0x26] = 'L', [0x27] = '\x80',
    [0x28] = '~', [0x29] = '\'', [0x2B] = ']',

    [0x2C] = 'Z', [0x2D] = 'X', [0x2E] = 'C', [0x2F] = 'V', [0x30] = 'B',
    [0x31] = 'N', [0x32] = 'M', [0x33] = ',', [0x34] = '.', [0x35] = ';',
    [0x37] = '*', [0x39] = ' ',

    [0x56] = '\\',
    [0x73] = '/',
    [0x7E] = ','
};

static const char abnt2_upper[SC_MAX + 1] = {
    [0x02] = '!', [0x03] = '@', [0x04] = '#', [0x05] = '$', [0x06] = '%',
    [0x07] = '"', [0x08] = '&', [0x09] = '*', [0x0A] = '(', [0x0B] = ')',
    [0x0C] = '_', [0x0D] = '+',

    [0x10] = 'Q', [0x11] = 'W', [0x12] = 'E', [0x13] = 'R', [0x14] = 'T',
    [0x15] = 'Y', [0x16] = 'U', [0x17] = 'I', [0x18] = 'O', [0x19] = 'P',
    [0x1A] = '`', [0x1B] = '{',

    [0x1E] = 'A', [0x1F] = 'S', [0x20] = 'D', [0x21] = 'F', [0x22] = 'G',
    [0x23] = 'H', [0x24] = 'J', [0x25] = 'K', [0x26] = 'L', [0x27] = '\x80',
    [0x28] = '^', [0x29] = '"', [0x2B] = '}',

    [0x2C] = 'Z', [0x2D] = 'X', [0x2E] = 'C', [0x2F] = 'V', [0x30] = 'B',
    [0x31] = 'N', [0x32] = 'M', [0x33] = '<', [0x34] = '>', [0x35] = ':',
    [0x37] = '*', [0x39] = ' ',

    [0x56] = '|',
    [0x73] = '?',
    [0x7E] = ','
};

extern volatile int command_ready;
extern char cmd_buffer[256];

static void keyboard_callback(registers_t *regs) {
    uint8_t scancode = port_byte_in(0x60);

    if (scancode == LSHIFT_DOWN || scancode == RSHIFT_DOWN) {
        shift_pressed = 1;
        return;
    }
    if (scancode == LSHIFT_UP || scancode == RSHIFT_UP) {
        shift_pressed = 0;
        return;
    }

    if (command_ready) return;

    if (scancode > SC_MAX) return;

    if (scancode == BACKSPACE) {
        if (key_buffer[0] != '\0') {
            backspace(key_buffer);
            kprint_backspace();
        }
    } else if (scancode == ENTER) {
        kprint("\n");
        strcpy(cmd_buffer, key_buffer);
        key_buffer[0] = '\0';
        command_ready = 1;
    } else {
        char letter = shift_pressed ? abnt2_upper[scancode] : abnt2_lower[scancode];
        if (letter == 0) return;

        char str[2] = {letter, '\0'};
        append(key_buffer, letter);
        kprint(str);
    }

    UNUSED(regs);
}

void init_keyboard() {
    register_interrupt_handler(IRQ1, keyboard_callback);
}
