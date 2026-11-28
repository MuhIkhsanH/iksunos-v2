#include "iksun.h"

volatile unsigned char* vga = (volatile unsigned char*) 0xb8000;
int cur_x = 0;
int cur_y = 0;
unsigned char theme_color = 0x0A;

unsigned char port_byte_in(unsigned short port) {
    unsigned char result;
    __asm__("in %%dx, %%al" : "=a" (result) : "d" (port));
    return result;
}

void port_byte_out(unsigned short port, unsigned char data) {
    __asm__("outb %%al, %%dx" : : "a" (data), "d" (port));
}

void set_cursor(int x, int y) {
    cur_x = x;
    cur_y = y;
    unsigned short pos = y * 80 + x;
    port_byte_out(0x3D4, 0x0F);
    port_byte_out(0x3D5, (unsigned char)(pos & 0xFF));
    port_byte_out(0x3D4, 0x0E);
    port_byte_out(0x3D5, (unsigned char)((pos >> 8) & 0xFF));
}

void put_char_at(int x, int y, char c, unsigned char color) {
    if (x < 0 || x >= 80 || y < 0 || y >= 25) return;
    int idx = (y * 80 + x) * 2;
    vga[idx] = c;
    vga[idx + 1] = color;
}

void print_str_at(int x, int y, const char* str, unsigned char color) {
    for (int i = 0; str[i] != '\0' && (x + i) < 80; i++) {
        put_char_at(x + i, y, str[i], color);
    }
}

void clear_screen() {
    for (int y = 0; y < 25; y++) {
        for (int x = 0; x < 80; x++) {
            put_char_at(x, y, ' ', theme_color);
        }
    }
    set_cursor(0, 0);
}

void scroll_if_needed() {
    if (cur_y >= 25) {
        for (int i = 0; i < 80 * 24 * 2; i++) {
            vga[i] = vga[i + 160];
        }
        for (int x = 0; x < 80; x++) {
            put_char_at(x, 24, ' ', theme_color);
        }
        cur_y = 24;
    }
}

void print_char(char c) {
    if (c == '\n') {
        cur_x = 0;
        cur_y++;
    } else if (c == '\b') {
        if (cur_x > 0) {
            cur_x--;
            put_char_at(cur_x, cur_y, ' ', theme_color);
        }
    } else {
        put_char_at(cur_x, cur_y, c, theme_color);
        cur_x++;
        if (cur_x >= 80) {
            cur_x = 0;
            cur_y++;
        }
    }
    scroll_if_needed();
    set_cursor(cur_x, cur_y);
}

void print(const char* str) {
    for (int i = 0; str[i] != '\0'; i++) print_char(str[i]);
}

void print_int(int num) {
    if (num == 0) { print_char('0'); return; }
    char buf[16];
    int i = 0;
    while (num > 0) { buf[i++] = (num % 10) + '0'; num /= 10; }
    while (i > 0) print_char(buf[--i]);
}

// --- String Utils ---
int str_len(const char* s) {
    int i = 0; while (s[i] != '\0') i++; return i;
}

int str_equal(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) return 0;
        i++;
    }
    return a[i] == b[i];
}

int str_starts_with(const char* str, const char* prefix) {
    int i = 0;
    while (prefix[i] != '\0') {
        if (str[i] != prefix[i]) return 0;
        i++;
    }
    return 1;
}

void str_copy(char* dest, const char* src) {
    int i = 0;
    while (src[i] != '\0') { dest[i] = src[i]; i++; }
    dest[i] = '\0';
}

// --- Keyboard Driver ---
int shift_on = 0, ctrl_on = 0, caps_on = 0, extended = 0;

const char map_norm[] = {
    0, 27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0, 'a','s','d','f','g','h','j','k','l',';','\'','`', 0,
    '\\','z','x','c','v','b','n','m',',','.','/', 0, '*', 0, ' '
};

const char map_shift[] = {
    0, 27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0, 'A','S','D','F','G','H','J','K','L',':','"','~', 0,
    '|','Z','X','C','V','B','N','M','<','>','?', 0, '*', 0, ' '
};

int get_key() {
    while (1) {
        if (port_byte_in(0x64) & 0x01) {
            unsigned char sc = port_byte_in(0x60);

            if (sc == 0xE0) { extended = 1; continue; }

            if (sc & 0x80) {
                unsigned char rel = sc & 0x7F;
                if (rel == 0x2A || rel == 0x36) shift_on = 0;
                if (rel == 0x1D) ctrl_on = 0;
                extended = 0;
                continue;
            }

            if (extended) {
                extended = 0;
                if (sc == 0x48) return KEY_UP;
                if (sc == 0x50) return KEY_DOWN;
                if (sc == 0x4B) return KEY_LEFT;
                if (sc == 0x4D) return KEY_RIGHT;
                continue;
            }

            if (sc == 0x2A || sc == 0x36) { shift_on = 1; continue; }
            if (sc == 0x1D) { ctrl_on = 1; continue; }
            if (sc == 0x3A) { caps_on = !caps_on; continue; }

            if (ctrl_on) {
                if (sc == 0x18) return KEY_CTRL_O; // O
                if (sc == 0x2D) return KEY_CTRL_X; // X
                if (sc == 0x25) return KEY_CTRL_K; // K
                if (sc == 0x16) return KEY_CTRL_U; // U
                continue;
            }

            if (sc < sizeof(map_norm)) {
                char c = map_norm[sc];
                if (c == 0) continue;
                if (c >= 'a' && c <= 'z') {
                    return (shift_on ^ caps_on) ? map_shift[sc] : c;
                }
                return shift_on ? map_shift[sc] : c;
            }
        }
    }
}

void reboot_system() {
    unsigned char good = 0x02;
    while (good & 0x02) good = port_byte_in(0x64);
    port_byte_out(0x64, 0xFE);
}