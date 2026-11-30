#include "iksun.h"

#define FS_MAGIC      0x494B5332  // "IKS2"
#define FS_START_LBA  100         // Mulai di sektor 100 (aman dari bootloader & kernel)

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

void fs_sync() {
    unsigned char sector[512];
    unsigned int lba = FS_START_LBA;

    // 1. Tulis Magic Header di sektor pertama (LBA 100)
    for (int i = 0; i < 512; i++) sector[i] = 0;
    *(unsigned int*)sector = FS_MAGIC;
    ata_write_sector(lba++, (const unsigned short*)sector);

    // 2. Tulis seluruh array nodes[] ke sektor-sektor berikutnya
    unsigned char* raw = (unsigned char*)nodes;
    unsigned int total_bytes = sizeof(nodes);
    unsigned int offset = 0;

    while (offset < total_bytes) {
        for (int i = 0; i < 512; i++) {
            sector[i] = (offset + i < total_bytes) ? raw[offset + i] : 0;
        }
        ata_write_sector(lba++, (const unsigned short*)sector);
        offset += 512;
    }
}

int fs_load() {
    unsigned char sector[512];
    unsigned int lba = FS_START_LBA;

    // Baca sektor header (LBA 100)
    ata_read_sector(lba++, (unsigned short*)sector);
    if (*(unsigned int*)sector != FS_MAGIC) {
        return 0; // Disk belum pernah diformat iksunOS
    }

    // Muat seluruh array nodes[] dari disk ke RAM
    unsigned char* raw = (unsigned char*)nodes;
    unsigned int total_bytes = sizeof(nodes);
    unsigned int offset = 0;

    while (offset < total_bytes) {
        ata_read_sector(lba++, (unsigned short*)sector);
        for (int i = 0; i < 512 && (offset + i) < total_bytes; i++) {
            raw[offset + i] = sector[i];
        }
        offset += 512;
    }
    return 1;
}

static int fs_find_child(int parent, const char* name) {
    for (int i = 1; i < MAX_NODES; i++) {
        if (nodes[i].used && nodes[i].parent_id == parent && str_equal(nodes[i].name, name)) {
            return i;
        }
    }
    return -1;
}

static int fs_make_entry(int parent, int is_dir, const char* name, const char* content) {
    for (int i = 1; i < MAX_NODES; i++) {
        if (!nodes[i].used) {
            nodes[i].used = 1;
            nodes[i].is_dir = is_dir;
            nodes[i].parent_id = parent;
            str_copy(nodes[i].name, name);
            if (!is_dir && content) {
                str_copy(nodes[i].data, content);
                nodes[i].size = str_len(content);
            } else {
                nodes[i].data[0] = '\0';
                nodes[i].size = 0;
            }
            return i;
        }
    }
    return -1;
}

static void fs_go_home() {
    int home = fs_find_child(0, "home");
    if (home != -1) {
        int user = fs_find_child(home, "iksun");
        if (user != -1) {
            current_dir = user;
            return;
        }
    }
    current_dir = 0;
}

void fs_init() {
    if (fs_load()) {
        fs_go_home();
        return;
    }

    for (int i = 0; i < MAX_NODES; i++) nodes[i].used = 0;

    nodes[0].used = 1;
    nodes[0].is_dir = 1;
    nodes[0].parent_id = 0;
    str_copy(nodes[0].name, "/");

    // Direktori standar FHS di root '/'
    fs_make_entry(0, 1, "bin", 0);
    int etc_id  = fs_make_entry(0, 1, "etc", 0);
    int home_id = fs_make_entry(0, 1, "home", 0);
    fs_make_entry(0, 1, "root", 0);
    fs_make_entry(0, 1, "tmp", 0);
    fs_make_entry(0, 1, "var", 0);

    // File konfigurasi sistem di /etc
    fs_make_entry(etc_id, 0, "hostname", "iksun-pc\n");
    fs_make_entry(etc_id, 0, "os-release", "NAME=\"iksunOS\"\nVERSION=\"0.4-modular\"\nARCH=\"i386\"\n");

    // Direktori user /home/iksun beserta subfoldernya
    int user_id = fs_make_entry(home_id, 1, "iksun", 0);
    fs_make_entry(user_id, 1, "Documents", 0);
    fs_make_entry(user_id, 1, "Downloads", 0);

    const char* intro = "Welcome to iksunOS!\nHome directory: /home/iksun\nType 'cd /' to inspect root filesystem.\n";
    fs_make_entry(user_id, 0, "readme.txt", intro);

    fs_go_home();
    fs_sync();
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
            fs_sync();
            return;
        }
    }
    print("mkdir: no space left on device\n");
}

void fs_cd(const char* name) {
    if (str_len(name) == 0 || str_equal(name, "~")) {
        fs_go_home();
        return;
    }

    int target = current_dir;
    int i = 0;

    if (name[0] == '/') {
        target = 0;
        i = 1;
    } else if (name[0] == '~' && (name[1] == '/' || name[1] == '\0')) {
        int home = fs_find_child(0, "home");
        int user = (home != -1) ? fs_find_child(home, "iksun") : -1;
        target = (user != -1) ? user : 0;
        i = (name[1] == '/') ? 2 : 1;
    }

    char token[MAX_NAME];
    while (name[i] != '\0') {
        while (name[i] == '/') i++;
        if (name[i] == '\0') break;

        int t = 0;
        while (name[i] != '\0' && name[i] != '/' && t < MAX_NAME - 1) {
            token[t++] = name[i++];
        }
        token[t] = '\0';

        if (str_equal(token, ".")) {
            continue;
        } else if (str_equal(token, "..")) {
            target = nodes[target].parent_id;
        } else {
            int next = fs_find_child(target, token);
            if (next == -1 || !nodes[next].is_dir) {
                print("cd: ");
                print(name);
                print(": No such file or directory\n");
                return;
            }
            target = next;
        }
    }

    current_dir = target;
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
        print("/");
        return;
    }
    int home = fs_find_child(0, "home");
    int user = (home != -1) ? fs_find_child(home, "iksun") : -1;
    if (user != -1 && current_dir == user) {
        print("~");
        return;
    }

    int path[16], depth = 0, cur = current_dir;
    while (cur != 0 && depth < 16) {
        if (user != -1 && cur == user) {
            print("~");
            for (int i = depth - 1; i >= 0; i--) {
                print("/");
                print(nodes[path[i]].name);
            }
            return;
        }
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
    fs_sync();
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
    fs_sync();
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
            fs_sync();
            return i;
        }
    }
    return -1;
}

char* fs_get_data(int id) { return nodes[id].data; }
int fs_get_size(int id) { return nodes[id].size; }
void fs_set_size(int id, int size) {
    nodes[id].size = size;
    fs_sync();
}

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
        fs_sync();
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
    fs_sync();
}