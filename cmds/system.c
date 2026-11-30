#include "../iksun.h"

extern struct CommandEntry __cmds_start[];
extern struct CommandEntry __cmds_end[];

void cmd_help(const char* args) {
    print("Available commands:\n");
    for (struct CommandEntry* c = __cmds_start; c < __cmds_end; c++) {
        print("  ");
        print(c->name);
        print(" - ");
        print(c->desc);
        print("\n");
    }
}
REGISTER_CMD("help", "List available commands", cmd_help);

void cmd_whoami(const char* args) { print("iksun\n"); }
REGISTER_CMD("whoami", "Print current user", cmd_whoami);

extern int net_init();
extern void net_ping(const unsigned char* gw_mac);
extern void net_test_arp();
extern int net_dns(const char* name, unsigned char* ip_out);
extern unsigned short rtl_io_base;

static int net_ensure_ready() {
    if (rtl_io_base) return 1;
    return net_init();
}

void cmd_ping(const char* args) {
    static const unsigned char gw_mac[6] = {0x52, 0x55, 0x0A, 0x00, 0x02, 0x02};
    if (!net_ensure_ready()) return;
    net_test_arp();
    net_ping(gw_mac);
}
REGISTER_CMD("ping", "Ping QEMU gateway 10.0.2.2", cmd_ping);

void cmd_dns(const char* args) {
    while (*args == ' ') args++;
    if (*args == '\0') {
        print("Usage: dns <name>\n");
        return;
    }
    if (!net_ensure_ready()) return;
    net_test_arp();

    unsigned char ip[4];
    print("Resolving ");
    print(args);
    print("...\n");
    if (net_dns(args, ip)) {
        print("IP: ");
        print_int(ip[0]); print(".");
        print_int(ip[1]); print(".");
        print_int(ip[2]); print(".");
        print_int(ip[3]); print("\n");
    } else {
        print("DNS failed\n");
    }
}
REGISTER_CMD("dns", "Resolve a hostname: dns <name>", cmd_dns);

void cmd_hostname(const char* args) { print("iksun-pc\n"); }
REGISTER_CMD("hostname", "Print system hostname", cmd_hostname);

void cmd_uname(const char* args) { print("iksunOS 0.4-modular i386\n"); }
REGISTER_CMD("uname", "Print OS architecture", cmd_uname);

void cmd_clear(const char* args) { clear_screen(); }
REGISTER_CMD("clear", "Clear terminal screen", cmd_clear);

void cmd_reboot(const char* args) { reboot_system(); }
REGISTER_CMD("reboot", "Reboot the system", cmd_reboot);

void cmd_sysinfo(const char* args) {
    unsigned int eax, ebx, ecx, edx;
    char vendor[13];
    __asm__("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "a"(0));
    *(unsigned int*)&vendor[0] = ebx;
    *(unsigned int*)&vendor[4] = edx;
    *(unsigned int*)&vendor[8] = ecx;
    vendor[12] = '\0';

    unsigned int total_mb = mem_get_total_kb() / 1024;
    unsigned int used_mb  = mem_get_used_kb() / 1024;

    print("OS  : iksunOS v0.4 (Modular Registry)\n");
    print("CPU : "); print(vendor); print("\n");
    print("RAM : "); print_int(used_mb); print(" MB / "); print_int(total_mb); print(" MB\n");
}
REGISTER_CMD("sysinfo", "Display CPU, RAM & OS info", cmd_sysinfo);

void cmd_free(const char* args) {
    unsigned int total = mem_get_total_kb();
    unsigned int used  = mem_get_used_kb();
    unsigned int free  = mem_get_free_kb();

    print("Memory (KB):\n");
    print("  Total : "); print_int(total); print(" KB ("); print_int(total / 1024); print(" MB)\n");
    print("  Used  : "); print_int(used);  print(" KB\n");
    print("  Free  : "); print_int(free);  print(" KB ("); print_int(free / 1024); print(" MB)\n");
}
REGISTER_CMD("free", "Display system RAM usage", cmd_free);

void cmd_history(const char* args) { print_history(); }
REGISTER_CMD("history", "Show command history", cmd_history);