#include "../cpu/isr.h"
#include "../drivers/screen.h"
#include "kernel.h"
#include "../libc/string.h"
#include "../libc/mem.h"
#include <stdint.h>
#include "file_sys.h"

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
    kprint("Executando monitoramento de registradores...\n");
}

void cmd_stack(char *args) {
    kprint("Mapeando a pilha de execucao...\n");
}

void cmd_step(char *args) {
    kprint("Ativando Trap Flag para execucao passo a passo...\n");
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
    {"RM", cmd_rm}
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

    kprint("Command not found.\n");
    kprint(current_dir->name);
    kprint(" > ");
}


void kernel_main() {
    isr_install();
    irq_install();
    fs_init();

    kprint("\n~$ ");

}
