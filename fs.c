#include "iksun.h"

struct Node {
    int used;
    int is_dir;
    int parent_id;
    char name[MAX_NAME];
    char data[MAX_DATA];
    int size;
};

struct Node nodes[MAX_NODES];
int current_dir = 0; // 0 is root '/'

void fs_init() {
    for (int i = 0; i < MAX_NODES; i++) nodes[i].used = 0;

    // Root directory (ID 0)
    nodes[0].used = 1;
    nodes[0].is_dir = 1;
    nodes[0].parent_id = 0;
    str_copy(nodes[0].name, "/");

    // Create welcome file
    int id = fs_open_or_create("readme.txt");
    const char* intro = "Welcome to iksunOS!\nType 'nano readme.txt' to edit this file.\nPress Ctrl+X -> Y -> Enter to save.";
    str_copy(nodes[id].data, intro);
    nodes[id].size = str_len(intro);
}

int find_in_current(const char* name) {
    for (int i = 1; i < MAX_NODES; i++) {
        if (nodes[i].used && nodes[i].parent_id == current_dir && str_equal(nodes[i].name, name)) {
            return i;
        }
    }
    return -1;
}

void fs_mkdir(const char* name) {
    if (str_len(name) == 0) { print("mkdir: missing operand\n"); return; }
    if (find_in_current(name) != -1) { print("mkdir: cannot create directory: File exists\n"); return; }

    for (int i = 1; i < MAX_NODES; i++) {
        if (!nodes[i].used) {
            nodes[i].used = 1;
            nodes[i].is_dir = 1;
            nodes[i].parent_id = current_dir;
            str_copy(nodes[i].name, name);
            nodes[i].size = 0;
            return;
        }
    }
    print("mkdir: no space left on device\n");
}

void fs_cd(const char* name) {
    if (str_len(name) == 0 || str_equal(name, "/")) {
        current_dir = 0;
        return;
    }
    if (str_equal(name, "..")) {
        current_dir = nodes[current_dir].parent_id;
        return;
    }
    int id = find_in_current(name);
    if (id == -1 || !nodes[id].is_dir) {
        print("cd: ");
        print(name);
        print(": No such file or directory\n");
        return;
    }
    current_dir = id;
}

void fs_pwd() {
    if (current_dir == 0) { print("/\n"); return; }
    int path[16], depth = 0, cur = current_dir;
    while (cur != 0 && depth < 16) {
        path[depth++] = cur;
        cur = nodes[cur].parent_id;
    }
    for (int i = depth - 1; i >= 0; i--) {
        print("/");
        print(nodes[path[i]].name);
    }
    print("\n");
}

void fs_print_prompt_path() {
    if (current_dir == 0) {
        print("~");
        return;
    }
    int path[16], depth = 0, cur = current_dir;
    while (cur != 0 && depth < 16) {
        path[depth++] = cur;
        cur = nodes[cur].parent_id;
    }
    for (int i = depth - 1; i >= 0; i--) {
        print("/");
        print(nodes[path[i]].name);
    }
}

void fs_ls() {
    int count = 0;
    for (int i = 1; i < MAX_NODES; i++) {
        if (nodes[i].used && nodes[i].parent_id == current_dir) {
            if (nodes[i].is_dir) {
                print("  [DIR]  ");
                print(nodes[i].name);
                print("/\n");
            } else {
                print("  [FILE] ");
                print(nodes[i].name);
                print(" (");
                print_int(nodes[i].size);
                print(" B)\n");
            }
            count++;
        }
    }
    if (count == 0) print("  (empty)\n");
}

void fs_cat(const char* name) {
    int id = find_in_current(name);
    if (id == -1 || nodes[id].is_dir) {
        print("cat: ");
        print(name);
        print(": No such file or directory\n");
        return;
    }
    print(nodes[id].data);
    print("\n");
}

void fs_rm(const char* name) {
    int id = find_in_current(name);
    if (id == -1) {
        print("rm: cannot remove '");
        print(name);
        print("': No such file or directory\n");
        return;
    }
    nodes[id].used = 0;
}

void fs_rmdir(const char* name) {
    if (str_len(name) == 0) {
        print("rmdir: missing operand\n");
        return;
    }
    int id = find_in_current(name);
    if (id == -1) {
        print("rmdir: failed to remove '");
        print(name);
        print("': No such file or directory\n");
        return;
    }
    if (!nodes[id].is_dir) {
        print("rmdir: failed to remove '");
        print(name);
        print("': Not a directory\n");
        return;
    }
    for (int i = 1; i < MAX_NODES; i++) {
        if (nodes[i].used && nodes[i].parent_id == id) {
            print("rmdir: failed to remove '");
            print(name);
            print("': Directory not empty\n");
            return;
        }
    }
    nodes[id].used = 0;
}

int fs_open_or_create(const char* name) {
    int id = find_in_current(name);
    if (id != -1) return nodes[id].is_dir ? -1 : id;

    for (int i = 1; i < MAX_NODES; i++) {
        if (!nodes[i].used) {
            nodes[i].used = 1;
            nodes[i].is_dir = 0;
            nodes[i].parent_id = current_dir;
            str_copy(nodes[i].name, name);
            nodes[i].data[0] = '\0';
            nodes[i].size = 0;
            return i;
        }
    }
    return -1;
}

char* fs_get_data(int id) { return nodes[id].data; }
int fs_get_size(int id) { return nodes[id].size; }
void fs_set_size(int id, int size) { nodes[id].size = size; }

void fs_mv(const char* src, const char* dst) {
    if (str_len(src) == 0 || str_len(dst) == 0) {
        print("Usage: mv <source> <dest>\n");
        return;
    }

    int sid = find_in_current(src);
    if (sid == -1) {
        print("mv: cannot stat '");
        print(src);
        print("': No such file or directory\n");
        return;
    }

    int target_dir = -1;
    if (str_equal(dst, "/")) {
        target_dir = 0;
    } else if (str_equal(dst, "..")) {
        target_dir = nodes[current_dir].parent_id;
    } else {
        const char* clean_dst = (dst[0] == '/') ? dst + 1 : dst;
        int did = find_in_current(clean_dst);
        if (did != -1 && nodes[did].is_dir) {
            target_dir = did;
        }
    }

    if (target_dir != -1) {
        if (target_dir == sid) {
            print("mv: cannot move directory into itself\n");
            return;
        }
        for (int i = 1; i < MAX_NODES; i++) {
            if (nodes[i].used && nodes[i].parent_id == target_dir && str_equal(nodes[i].name, nodes[sid].name)) {
                nodes[i].used = 0;
            }
        }
        nodes[sid].parent_id = target_dir;
        return;
    }

    if (dst[0] == '/') {
        print("mv: cannot move to '");
        print(dst);
        print("': No such directory\n");
        return;
    }

    int existing = find_in_current(dst);
    if (existing != -1) {
        if (nodes[existing].is_dir) {
            print("mv: cannot overwrite directory with non-directory\n");
            return;
        }
        nodes[existing].used = 0;
    }
    str_copy(nodes[sid].name, dst);
}