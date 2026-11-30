#ifndef IKSUN_H
#define IKSUN_H

// --- Key Codes Khusus ---
#define KEY_UP      1001
#define KEY_DOWN    1002
#define KEY_LEFT    1003
#define KEY_RIGHT   1004
#define KEY_CTRL_O  1015
#define KEY_CTRL_X  1024
#define KEY_CTRL_K  1011
#define KEY_CTRL_U  1021

// --- VGA & Layar ---
extern unsigned char theme_color;
void clear_screen();
void set_cursor(int x, int y);
void put_char_at(int x, int y, char c, unsigned char color);
void print_str_at(int x, int y, const char* str, unsigned char color);
void print_char(char c);
void print(const char* str);
void print_int(int num);

// --- Keyboard ---
int get_key();

// --- String Helpers ---
int str_len(const char* s);
int str_equal(const char* a, const char* b);
int str_starts_with(const char* str, const char* prefix);
void str_copy(char* dest, const char* src);

// --- Filesystem (Folder + File) ---
#define MAX_NODES 64
#define MAX_NAME  32
#define MAX_DATA  2048

void fs_init();
void fs_ls();
void fs_mkdir(const char* name);
void fs_cd(const char* name);
void fs_pwd();
void fs_print_prompt_path();
void fs_cat(const char* name);
int ata_write_sector(unsigned int lba, const unsigned short* buffer);
void fs_rm(const char* name);
void fs_rmdir(const char* name);
void fs_mv(const char* src, const char* dst);
int  fs_open_or_create(const char* name);
char* fs_get_data(int id);
int  fs_get_size(int id);
void fs_set_size(int id, int size);

// --- GNU Nano Clone ---
void run_nano(const char* filename);

// --- Hardware ---
void reboot_system();

// --- Command Dispatcher ---
void execute_command(const char* cmd);

// --- Self-Registering Command Registry ---
typedef void (*cmd_func_t)(const char* args);

struct CommandEntry {
    const char* name;
    const char* desc;
    cmd_func_t func;
};

#define REGISTER_CMD(cmd_name, cmd_desc, fn) \
    static struct CommandEntry __cmd_##fn \
    __attribute__((used, section(".cmds"))) = { cmd_name, cmd_desc, fn }

void dispatch_command(const char* input);
void print_history();

int ata_read_sector(unsigned int lba, unsigned short* buffer);
int ata_write_sector(unsigned int lba, const unsigned short* buffer);

// --- Memory Management (RAM & Heap) ---
void mem_init();
void* kmalloc(unsigned int size);
void kfree(void* ptr);
unsigned int mem_get_total_kb();
unsigned int mem_get_used_kb();
unsigned int mem_get_free_kb();


#endif