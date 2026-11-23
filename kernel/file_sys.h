#ifndef FILE_SYS_H
#define FILE_SYS_H

#include <stdint.h>

#define MAX_CHILDREN 10
#define MAX_NAME_LEN 32
#define DEFAULT_FILE_SIZE 64

typedef struct fs_node {
    char name[MAX_NAME_LEN];
    int is_directory;

    uint32_t size;
    uint32_t physical_addr;

    struct fs_node *parent;
    struct fs_node *children[MAX_CHILDREN];
    int num_children;
} fs_node_t;

extern fs_node_t root_dir;
extern fs_node_t *current_dir;

void fs_init();
fs_node_t* fs_create_node(char *name, int is_dir, uint32_t size, uint32_t phys_addr);
void fs_add_child(fs_node_t *parent, fs_node_t *child);
fs_node_t* fs_find_child(fs_node_t *parent, char *name);

void cmd_ls(char *args);
void cmd_mkdir(char *args);
void cmd_cd(char *args);
void cmd_mkfile(char *args);
void cmd_resize(char *args);
void fs_delete_recursive(fs_node_t *node);
void cmd_rm(char *args);

#endif
