#include "iksun.h"

extern struct CommandEntry __cmds_start[];
extern struct CommandEntry __cmds_end[];

char history[16][128];
int hist_count = 0;

void print_history() {
    for (int i = 0; i < hist_count; i++) {
        print("  ");
        print_int(i + 1);
        print("  ");
        print(history[i]);
        print("\n");
    }
}

void print_prompt() {
    print("iksun@os:");
    fs_print_prompt_path();
    print("$ ");
}

void dispatch_command(const char* input) {
    if (str_len(input) == 0) return;

    char name[32];
    int i = 0;
    while (input[i] != '\0' && input[i] != ' ' && i < 31) {
        name[i] = input[i];
        i++;
    }
    name[i] = '\0';

    while (input[i] == ' ') i++;
    const char* args = input + i;

    for (struct CommandEntry* c = __cmds_start; c < __cmds_end; c++) {
        if (str_equal(name, c->name)) {
            c->func(args);
            return;
        }
    }

    print("iksunOS: command not found: ");
    print(name);
    print("\n");
}

void replace_input_line(char* cmd, int* idx, const char* new_text) {
    while (*idx > 0) {
        (*idx)--;
        print_char('\b');
    }
    int i = 0;
    while (new_text[i] != '\0' && i < 126) {
        cmd[i] = new_text[i];
        print_char(new_text[i]);
        i++;
    }
    cmd[i] = '\0';
    *idx = i;
}

extern void timer_init();

void main() {
    fs_init();
    timer_init();
    clear_screen();

    print("==========================================\n");
    print("           WELCOME TO iksunOS             \n");
    print("   32-bit Bare Metal Operating System     \n");
    print("==========================================\n\n");
    print("Type 'help' to see available commands.\n\n");

    extern int net_init();
    extern void net_test_arp();
    //if (net_init()) net_test_arp();

    char cmd[128];
    int idx = 0;

    int hist_pos = 0;

    print_prompt();

    while (1) {
        int k = get_key();

        if (k == '\n') {
            print_char('\n');
            cmd[idx] = '\0';

            if (idx > 0) {
                if (hist_count == 0 || !str_equal(history[hist_count - 1], cmd)) {
                    if (hist_count < 16) {
                        str_copy(history[hist_count++], cmd);
                    } else {
                        for (int h = 1; h < 16; h++) {
                            str_copy(history[h - 1], history[h]);
                        }
                        str_copy(history[15], cmd);
                    }
                }
            }
            hist_pos = hist_count;

            dispatch_command(cmd);
            idx = 0;
            print_prompt();
        } else if (k == KEY_UP) {
            if (hist_pos > 0) {
                hist_pos--;
                replace_input_line(cmd, &idx, history[hist_pos]);
            }
        } else if (k == KEY_DOWN) {
            if (hist_pos < hist_count) {
                hist_pos++;
                if (hist_pos == hist_count) {
                    replace_input_line(cmd, &idx, "");
                } else {
                    replace_input_line(cmd, &idx, history[hist_pos]);
                }
            }
        } else if (k == '\b') {
            if (idx > 0) {
                idx--;
                print_char('\b');
            }
        } else if (k >= 32 && k <= 126 && idx < 126) {
            cmd[idx++] = (char)k;
            print_char((char)k);
        }
    }
}