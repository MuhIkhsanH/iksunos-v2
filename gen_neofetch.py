#!/usr/bin/env python3
with open("neofetch.txt", "r", encoding="utf-8") as f:
    lines = [line.rstrip("\n") for line in f if line.strip() != ""]

orig_w = max(len(r) for r in lines)
orig_h = len(lines)

# Skala ke 78 kolom agar muat penuh 1 baris di VGA Text Mode 80x25 tanpa wrap
target_w = min(orig_w, 78)
scale_ratio = target_w / orig_w
target_h = max(4, int(round(orig_h * scale_ratio)))

c_rows = []
for y in range(target_h):
    src_y = min(orig_h - 1, int(y * orig_h / target_h))
    src_row = lines[src_y]
    row_chars = []
    for x in range(target_w):
        src_x = min(len(src_row) - 1, int(x * orig_w / target_w))
        row_chars.append(src_row[src_x])
    escaped = "".join(row_chars).replace("\\", "\\\\").replace('"', '\\"')
    c_rows.append(f'    {{"{escaped}", {src_y}}}')

c_code = f"""#include "../iksun.h"

typedef struct {{
    const char* text;
    int orig_y;
}} LogoRow;

static const LogoRow logo_rows[] = {{
{",\n".join(c_rows)}
}};

#define LOGO_ROWS {len(c_rows)}
#define ORIG_W {orig_w}
#define TARGET_W {target_w}

void cmd_neofetch(const char* args) {{
    (void)args;
    clear_screen();

    // 1. Cetak Logo ASCII iksunOS dengan warna VGA 4-bit langsung ke koordinat layar
    for (int y = 0; y < LOGO_ROWS; y++) {{
        const char* row = logo_rows[y].text;
        int src_y = logo_rows[y].orig_y;

        for (int x = 0; row[x] != '\\0'; x++) {{
            char ch = row[x];
            int orig_x = (x * ORIG_W) / TARGET_W;
            unsigned char col = 0x08; // Abu-abu gelap untuk bingkai

            if (src_y < 9 && (ch == '#' || ch == '*' || ch == '+')) {{
                col = 0x0B; // Cyan terang untuk "iksun"
            }} else if (src_y < 9 && ch == '=' && orig_x > 60) {{
                col = 0x0E; // Kuning terang untuk "OS"
            }}

            char buf[2] = {{ch, '\\0'}};
            print_str_at(x + 1, y + 1, buf, col);
        }}
    }}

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
    for (int i = 0; i < info_y + 6; i++) {{
        print("\\n");
    }}
}}

REGISTER_CMD("neofetch", "Display system info with ASCII logo", cmd_neofetch);
"""

with open("cmds/neofetch.c", "w", encoding="utf-8") as f:
    f.write(c_code)

print(f"[OK] cmds/neofetch.c berhasil dibuat ({target_w}x{target_h} karakter)!")