#include "../iksun.h"

void parse_two_args(const char* input, char* a1, char* a2) {
    int i = 0, j = 0;
    while (input[i] && input[i] != ' ') a1[j++] = input[i++];
    a1[j] = '\0';
    while (input[i] == ' ') i++;
    j = 0;
    while (input[i]) a2[j++] = input[i++];
    a2[j] = '\0';
}

void cmd_ls(const char* args) { fs_ls(); }
REGISTER_CMD("ls", "List directory contents", cmd_ls);

void cmd_mkdir(const char* args) { fs_mkdir(args); }
REGISTER_CMD("mkdir", "Create a directory", cmd_mkdir);

void cmd_cd(const char* args) { fs_cd(args); }
REGISTER_CMD("cd", "Change directory", cmd_cd);

void cmd_pwd(const char* args) { fs_pwd(); }
REGISTER_CMD("pwd", "Print working directory", cmd_pwd);

void cmd_cat(const char* args) { fs_cat(args); }
REGISTER_CMD("cat", "Print file contents", cmd_cat);

void cmd_rm(const char* args) { fs_rm(args); }
REGISTER_CMD("rm", "Remove file or directory", cmd_rm);

void cmd_rmdir(const char* args) { fs_rmdir(args); }
REGISTER_CMD("rmdir", "Remove empty directory", cmd_rmdir);

void cmd_nano(const char* args) { run_nano(args); }
REGISTER_CMD("nano", "Edit text file", cmd_nano);

void cmd_touch(const char* args) {
    if (str_len(args) == 0) { print("touch: missing file operand\n"); return; }
    fs_open_or_create(args);
}
REGISTER_CMD("touch", "Create an empty file", cmd_touch);

void cmd_cp(const char* args) {
    char src[MAX_NAME], dst[MAX_NAME];
    parse_two_args(args, src, dst);
    int sid = fs_open_or_create(src);
    if (sid == -1 || str_len(dst) == 0) { print("Usage: cp <source> <dest>\n"); return; }
    int did = fs_open_or_create(dst);
    if (did != -1) {
        str_copy(fs_get_data(did), fs_get_data(sid));
        fs_set_size(did, fs_get_size(sid));
    }
}
REGISTER_CMD("cp", "Copy file", cmd_cp);

void cmd_mv(const char* args) {
    char src[MAX_NAME], dst[MAX_NAME];
    parse_two_args(args, src, dst);
    fs_mv(src, dst);
}
REGISTER_CMD("mv", "Move or rename file", cmd_mv);