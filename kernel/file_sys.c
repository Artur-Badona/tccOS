#include "file_sys.h"
#include "../libc/string.h"
#include "../libc/mem.h"
#include "../drivers/screen.h"

fs_node_t root_dir;
fs_node_t *current_dir;

int str_to_int(char *str) {
    int res = 0;
    for (int i = 0; str[i] != '\0' && str[i] >= '0' && str[i] <= '9'; ++i) {
        res = res * 10 + str[i] - '0';
    }
    return res;
}

void fs_init() {
    strcpy(root_dir.name, "/");
    root_dir.is_directory = 1;
    root_dir.size = 0;
    root_dir.physical_addr = 0;
    root_dir.parent = &root_dir;
    root_dir.num_children = 0;

    current_dir = &root_dir;
}

fs_node_t* fs_create_node(char *name, int is_dir, uint32_t size, uint32_t phys_addr) {
    uint32_t addr;
    fs_node_t *new_node = (fs_node_t *)kmalloc(sizeof(fs_node_t), 0, &addr);

    strcpy(new_node->name, name);
    new_node->is_directory = is_dir;
    new_node->size = size;
    new_node->physical_addr = phys_addr;
    new_node->parent = 0;
    new_node->num_children = 0;

    return new_node;
}

void fs_add_child(fs_node_t *parent, fs_node_t *child) {
    if (parent->num_children >= MAX_CHILDREN) {
        kprint("Erro: Diretorio cheio.\n");
        return;
    }
    child->parent = parent;
    parent->children[parent->num_children++] = child;
}

fs_node_t* fs_find_child(fs_node_t *parent, char *name) {
    for (int i = 0; i < parent->num_children; i++) {
        if (strcmp(parent->children[i]->name, name) == 0) {
            return parent->children[i];
        }
    }
    return 0;
}

void cmd_ls(char *args) {
    if (current_dir->num_children == 0) {
        return;
    }
    for (int i = 0; i < current_dir->num_children; i++) {
        kprint(current_dir->children[i]->name);
        if (current_dir->children[i]->is_directory) {
            kprint(" (DIR)\n");
        } else {
            kprint(" (ARQ - ");
            char size_str[16];
            int_to_ascii(current_dir->children[i]->size, size_str);
            kprint(size_str);
            kprint(" bytes)\n");
        }
    }
}

void cmd_mkdir(char *args) {
    if (args[0] == '\0') {
        kprint("Uso: MKDIR [nome]\n");
        return;
    }
    if (fs_find_child(current_dir, args) != 0) {
        kprint("Erro: Nome ja existe no diretorio.\n");
        return;
    }

    fs_node_t *new_dir = fs_create_node(args, 1, 0, 0);
    fs_add_child(current_dir, new_dir);
    kprint("Diretorio criado.\n");
}

void cmd_cd(char *args) {
    if (args[0] == '\0') {
        kprint("Uso: CD [nome]\n");
        return;
    }
    if (strcmp(args, "..") == 0) {
        current_dir = current_dir->parent;
        return;
    }

    fs_node_t *target = fs_find_child(current_dir, args);
    if (target == 0) {
        kprint("Diretorio nao encontrado.\n");
    } else if (target->is_directory == 0) {
        kprint("Erro: Alvo e um arquivo, nao um diretorio.\n");
    } else {
        current_dir = target;
    }
}

void cmd_mkfile(char *args) {
    if (args[0] == '\0') {
        kprint("Uso: MKFILE [nome]\n");
        return;
    }
    if (fs_find_child(current_dir, args) != 0) {
        kprint("Erro: Nome ja existe no diretorio.\n");
        return;
    }

    uint32_t phys_addr = 0;
    if (DEFAULT_FILE_SIZE > 0) {
        kmalloc(DEFAULT_FILE_SIZE, 0, &phys_addr);
    }

    fs_node_t *new_file = fs_create_node(args, 0, DEFAULT_FILE_SIZE, phys_addr);
    fs_add_child(current_dir, new_file);

    kprint("Arquivo criado (");
    char size_str[16];
    int_to_ascii(DEFAULT_FILE_SIZE, size_str);
    kprint(size_str);
    kprint(" bytes) em ");
    char hex_str[16];
    hex_to_ascii(phys_addr, hex_str);
    kprint(hex_str);
    kprint("\n");
}

void cmd_resize(char *args) {
    char name[MAX_NAME_LEN];
    char size_str[16];

    split_args(args, name, size_str);

    if (name[0] == '\0') {
        kprint("Uso: RESIZE [nome] [novo tamanho]\n");
        return;
    }

    fs_node_t *target = fs_find_child(current_dir, name);
    if (target == 0) {
        kprint("Erro: Arquivo nao encontrado no diretorio atual.\n");
        return;
    }
    if (target->is_directory) {
        kprint("Erro: Alvo e um diretorio.\n");
        return;
    }

    if (size_str[0] == '\0') {
        kprint("Uso: RESIZE [nome] [novo tamanho]\n");
        return;
    }

    int new_size = str_to_int(size_str);
    uint32_t new_phys_addr = 0;

    if (new_size > 0) {
        kmalloc(new_size, 0, &new_phys_addr);
    }

    target->size = new_size;
    target->physical_addr = new_phys_addr;

    kprint("Tamanho alterado para ");
    kprint(size_str);
    kprint(" bytes. Novo endereco fisico: ");
    char hex_str[16];
    hex_to_ascii(new_phys_addr, hex_str);
    kprint(hex_str);
    kprint("\n");
}

void fs_delete_recursive(fs_node_t *node) {
    if (node == 0) return;

    for (int i = 0; i < node->num_children; i++) {
        fs_delete_recursive(node->children[i]);
        node->children[i] = 0;
    }

    node->num_children = 0;
    node->parent = 0;
    node->size = 0;
    node->physical_addr = 0;
}

void cmd_rm(char *args) {
    if (args[0] == '\0') {
        kprint("Uso: RM [nome]\n");
        return;
    }

    int target_index = -1;
    for (int i = 0; i < current_dir->num_children; i++) {
        if (strcmp(current_dir->children[i]->name, args) == 0) {
            target_index = i;
            break;
        }
    }

    if (target_index == -1) {
        kprint("Erro: Arquivo ou diretorio nao e parte deste diretorio.\n");
        return;
    }

    fs_node_t *target = current_dir->children[target_index];
    int was_dir = target->is_directory;

    fs_delete_recursive(target);

    for (int i = target_index; i < current_dir->num_children - 1; i++) {
        current_dir->children[i] = current_dir->children[i + 1];
    }
    current_dir->children[current_dir->num_children - 1] = 0;
    current_dir->num_children--;

    if (was_dir) {
        kprint("Diretorio deletado.\n");
    } else {
        kprint("Arquivo deletado.\n");
    }
}
