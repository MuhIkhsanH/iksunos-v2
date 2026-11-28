#include "../iksun.h"

typedef struct {
    const char* text;
    int orig_y;
} LogoRow;

static const LogoRow logo_rows[] = {
    {"....   ##+ ##.                                                             ...", 0},
    {"-...   **  ##.                                       --====--    -======    ..", 1},
    {"....       ##.          .                           ==      =-   =         ...", 2},
    {"....   ##  ##.  ###  #####*#  ###   ###  #*######   =        =   =         ...", 3},
    {"....   ##  ######    +#####   ###   ###  #*    ##  =-        =       .-=   ...", 5},
    {"....   ##  ###**##        ##* ###   ###  ##    #*   -       .=         ==  ..-", 6},
    {"-....  ##  ##-   ##* ###*###  #*#######  *#    ##   ==-.   ===   =    -=  ...-", 7},
    {"--.... ##  ##-   ##*  *###-     #*#=#*#  **    #*      +===      -=====  ...--", 8},
    {"----...                                                                ..----=", 10},
    {"-----.....                                                           ...----==", 11},
    {"==-----....                                                        ...-----===", 12}
};

#define LOGO_ROWS 11
#define ORIG_W 102
#define TARGET_W 78

void cmd_neofetch(const char* args) {
    (void)args;
    clear_screen();

    // 1. Cetak Logo ASCII iksunOS dengan warna VGA 4-bit langsung ke koordinat layar
    for (int y = 0; y < LOGO_ROWS; y++) {
        const char* row = logo_rows[y].text;
        int src_y = logo_rows[y].orig_y;

        for (int x = 0; row[x] != '\0'; x++) {
            char ch = row[x];
            int orig_x = (x * ORIG_W) / TARGET_W;
            unsigned char col = 0x08; // Abu-abu gelap untuk bingkai

            if (src_y < 9 && (ch == '#' || ch == '*' || ch == '+')) {
                col = 0x0B; // Cyan terang untuk "iksun"
            } else if (src_y < 9 && ch == '=' && orig_x > 60) {
                col = 0x0E; // Kuning terang untuk "OS"
            }

            char buf[2] = {ch, '\0'};
            print_str_at(x + 1, y + 1, buf, col);
        }
    }

    // 2. Cetak Info Sistem (OS, Host, Kernel) di bawah logo
    int info_y = LOGO_ROWS + 2;
    print_str_at(2, info_y,     "iksun@iksun-pc", 0x0B);
    print_str_at(2, info_y + 1, "--------------", 0x08);

    print_str_at(2, info_y + 2, "OS:", 0x0B);
    print_str_at(6, info_y + 2, "iksunOS 0.4-modular i386", 0x0F);

    print_str_at(2, info_y + 3, "Host:", 0x0B);
    print_str_at(8, info_y + 3, "QEMU Standard PC (i440FX)", 0x0F);

    print_str_at(2, info_y + 4, "Kernel:", 0x0B);
    print_str_at(10, info_y + 4, "iksun-kernel 0.4.0-baremetal", 0x0F);

    // Geser kursor shell ke baris paling bawah setelah blok neofetch
    for (int i = 0; i < info_y + 6; i++) {
        print("\n");
    }
}

REGISTER_CMD("neofetch", "Display system info with ASCII logo", cmd_neofetch);
