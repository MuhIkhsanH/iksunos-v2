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

    print("OS  : iksunOS v0.4 (Modular Registry)\n");
    print("CPU : "); print(vendor); print("\n");
}
REGISTER_CMD("sysinfo", "Display CPU & OS info", cmd_sysinfo);

void cmd_history(const char* args) { print_history(); }
REGISTER_CMD("history", "Show command history", cmd_history);