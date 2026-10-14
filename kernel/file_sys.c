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
        kprint("Error: Directory is full.\n");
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
        kprint("Directory is empty.\n");
        return;
    }
    for (int i = 0; i < current_dir->num_children; i++) {
        kprint(current_dir->children[i]->name);
        if (current_dir->children[i]->is_directory) {
            kprint(" (DIR)\n");
        } else {
            kprint(" (FILE - ");
            char size_str[16];
            int_to_ascii(current_dir->children[i]->size, size_str);
            kprint(size_str);
            kprint(" bytes)\n");
        }
    }
}

void cmd_mkdir(char *args) {
    if (args[0] == '\0') {
        kprint("Usage: mkdir [name]\n");
        return;
    }
    if (fs_find_child(current_dir, args) != 0) {
        kprint("Error: Name already exists.\n");
        return;
    }

    fs_node_t *new_dir = fs_create_node(args, 1, 0, 0);
    fs_add_child(current_dir, new_dir);
    kprint("Directory created.\n");
}

void cmd_cd(char *args) {
    if (args[0] == '\0') {
        kprint("Usage: cd [name]\n");
        return;
    }
    if (strcmp(args, "..") == 0) {
        current_dir = current_dir->parent;
        return;
    }

    fs_node_t *target = fs_find_child(current_dir, args);
    if (target == 0) {
        kprint("Directory not found.\n");
    } else if (target->is_directory == 0) {
        kprint("Error: Target is a file, not a directory.\n");
    } else {
        current_dir = target;
    }
}

void cmd_mkfile(char *args) {
    char name[32];
    char size_str[16];

    split_args(args, name, size_str);

    if (name[0] == '\0' || size_str[0] == '\0') {
        kprint("Usage: mkfile [name] [size_in_bytes]\n");
        return;
    }
    if (fs_find_child(current_dir, name) != 0) {
        kprint("Error: Name already exists.\n");
        return;
    }

    int size = str_to_int(size_str);
    uint32_t phys_addr = 0;

    if (size > 0) {
        kmalloc(size, 0, &phys_addr);
    }

    fs_node_t *new_file = fs_create_node(name, 0, size, phys_addr);
    fs_add_child(current_dir, new_file);

    kprint("File created at physical address: 0x");
    char hex_str[16];
    hex_to_ascii(phys_addr, hex_str);
    kprint(hex_str);
    kprint("\n");
}
