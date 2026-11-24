#include "../cpu/isr.h"
#include "../drivers/screen.h"
#include "kernel.h"
#include "../libc/string.h"
#include "../libc/mem.h"
#include <stdint.h>
#include "file_sys.h"
#include "monitor.h"

#define NUM_COMMANDS (sizeof(command_table) / sizeof(shell_command_t))

typedef void (*command_func_t)(char *args);


typedef struct {
    char name[16];
    command_func_t handler;
} shell_command_t;


void cmd_end(char *args) {
    kprint("Stopping the CPU. Bye!\n");
    asm volatile("hlt");
}

void cmd_page(char *args) {
    uint32_t phys_addr;
    uint32_t page = kmalloc(1000, 1, &phys_addr);
    char page_str[16] = "";
    hex_to_ascii(page, page_str);
    char phys_str[16] = "";
    hex_to_ascii(phys_addr, phys_str);

    kprint("Page: "); kprint(page_str);
    kprint(", physical address: "); kprint(phys_str); kprint("\n");
}

void cmd_regs(char *args) {
    reg_monitor_toggle();
}

void cmd_stack(char *args) {
    kprint("Mapeando a pilha de execucao...\n");
}

void cmd_step(char *args) {
    kprint("Ativando Trap Flag para execucao passo a passo...\n");
}

static uint32_t fib(uint32_t n) {
    if (n <= 1) return n;
    return fib(n - 1) + fib(n - 2);
}

void cmd_fib(char *args) {
    if (args[0] == '\0') {
        kprint("Usage: FIB [n] (try 35-38)\n");
        return;
    }

    int n = str_to_int(args);
    kprint("Calculando...\n");

    uint32_t result = fib(n);

    char res_str[16];
    int_to_ascii(result, res_str);
    kprint("Resultado: ");
    kprint(res_str);
    kprint("\n");
}

shell_command_t command_table[] = {
    {"END", cmd_end},
    {"PAGE", cmd_page},
    {"REGS", cmd_regs},
    {"STACK", cmd_stack},
    {"STEP", cmd_step},
    {"LS", cmd_ls},
    {"MKDIR", cmd_mkdir},
    {"CD", cmd_cd},
    {"MKFILE", cmd_mkfile},
    {"RESIZE", cmd_resize},
    {"RM", cmd_rm},
    {"FIB", cmd_fib}
};


void user_input(char *input) {
    char cmd[16];
    char args[128];

    split_args(input, cmd, args);

    for (int i = 0; i < NUM_COMMANDS; i++) {
        if (strcmp(cmd, command_table[i].name) == 0) {
            command_table[i].handler(args);

            kprint(current_dir->name);
            kprint(" > ");
            return;
        }
    }

    kprint("Comando nao encontrado.\n");
    kprint(current_dir->name);
    kprint(" > ");
}


volatile int command_ready = 0;
char cmd_buffer[256];

void kernel_main() {
    isr_install();
    irq_install();
    fs_init();

    kprint("\n/ > ");

    while (1) {
        if (command_ready) {
            user_input(cmd_buffer);
            command_ready = 0;
        }
        asm volatile("hlt");
    }
}
