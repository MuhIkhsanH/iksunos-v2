#include "iksun.h"

char clipboard[256] = "";

void draw_bar(int y, unsigned char color) {
    for (int x = 0; x < 80; x++) put_char_at(x, y, ' ', color);
}

void run_nano(const char* filename) {
    if (str_len(filename) == 0) {
        print("Usage: nano <filename>\n");
        return;
    }

    int file_id = fs_open_or_create(filename);
    if (file_id == -1) {
        print("nano: cannot open file (is a directory or disk full)\n");
        return;
    }

    char buf[MAX_DATA];
    str_copy(buf, fs_get_data(file_id));
    int len = str_len(buf);
    int pos = len; // Posisi kursor di dalam buffer
    int modified = 0;
    char status_msg[64] = "";

    while (1) {
        // 1. Bersihkan area editor
        for (int y = 0; y < 25; y++)
            for (int x = 0; x < 80; x++)
                put_char_at(x, y, ' ', 0x0F);

        // 2. Top Header Bar persis GNU Nano
        draw_bar(0, 0x70);
        print_str_at(2, 0, "GNU nano 7.2 (iksunOS)", 0x70);
        print_str_at(32, 0, filename, 0x70);
        if (modified) print_str_at(68, 0, "Modified", 0x70);

        // 3. Render teks & hitung koordinat kursor (cx, cy)
        int x = 0, y = 2;
        int cx = 0, cy = 2;
        for (int i = 0; i <= len; i++) {
            if (i == pos) { cx = x; cy = y; }
            if (i == len) break;

            if (buf[i] == '\n') {
                x = 0;
                y++;
            } else {
                if (y < 22) put_char_at(x, y, buf[i], 0x0F);
                x++;
                if (x >= 80) { x = 0; y++; }
            }
        }

        // 4. Status Bar & Shortcut Bar di bawah (Baris 22, 23, 24)
        if (status_msg[0] != '\0') {
            draw_bar(22, 0x70);
            print_str_at(2, 22, status_msg, 0x70);
            status_msg[0] = '\0';
        }

        print_str_at(0, 23, "^O", 0x70); print_str_at(3, 23, "Write Out", 0x0F);
        print_str_at(18, 23, "^K", 0x70); print_str_at(21, 23, "Cut", 0x0F);
        print_str_at(34, 23, "^U", 0x70); print_str_at(37, 23, "Paste", 0x0F);

        print_str_at(0, 24, "^X", 0x70); print_str_at(3, 24, "Exit", 0x0F);

        set_cursor(cx, cy);

        // 5. Tangkap Input Keyboard
        int k = get_key();

        if (k == KEY_LEFT) {
            if (pos > 0) pos--;
        } else if (k == KEY_RIGHT) {
            if (pos < len) pos++;
        } else if (k == KEY_UP) {
            // Geser ke baris sebelumnya
            int temp = pos;
            while (temp > 0 && buf[temp - 1] != '\n') temp--;
            if (temp > 0) {
                int col = pos - temp;
                temp--; // Lewati '\n'
                int line_start = temp;
                while (line_start > 0 && buf[line_start - 1] != '\n') line_start--;
                int prev_len = temp - line_start;
                pos = line_start + (col < prev_len ? col : prev_len);
            }
        } else if (k == KEY_DOWN) {
            // Geser ke baris berikutnya
            int line_start = pos;
            while (line_start > 0 && buf[line_start - 1] != '\n') line_start--;
            int col = pos - line_start;
            int next_nl = pos;
            while (next_nl < len && buf[next_nl] != '\n') next_nl++;
            if (next_nl < len) {
                int next_start = next_nl + 1;
                int next_end = next_start;
                while (next_end < len && buf[next_end] != '\n') next_end++;
                int next_len = next_end - next_start;
                pos = next_start + (col < next_len ? col : next_len);
            }
        } else if (k == KEY_CTRL_O) {
            // Alur Ctrl+O -> Enter
            draw_bar(22, 0x70);
            print_str_at(0, 22, "File Name to Write: ", 0x70);
            print_str_at(20, 22, filename, 0x70);
            set_cursor(20 + str_len(filename), 22);
            int confirm = get_key();
            if (confirm == '\n') {
                str_copy(fs_get_data(file_id), buf);
                fs_set_size(file_id, len);
                modified = 0;
                str_copy(status_msg, "[ Wrote lines to file ]");
            } else {
                str_copy(status_msg, "[ Cancelled ]");
            }
        } else if (k == KEY_CTRL_X) {
            // Alur Ctrl+X -> Y -> Enter
            if (!modified) {
                clear_screen();
                return;
            }
            draw_bar(22, 0x70);
            print_str_at(0, 22, "Save modified buffer?  (Y/N/Ctrl+C)", 0x70);
            set_cursor(36, 22);
            int ans = get_key();
            if (ans == 'y' || ans == 'Y') {
                draw_bar(22, 0x70);
                print_str_at(0, 22, "File Name to Write: ", 0x70);
                print_str_at(20, 22, filename, 0x70);
                set_cursor(20 + str_len(filename), 22);
                int confirm = get_key();
                if (confirm == '\n') {
                    str_copy(fs_get_data(file_id), buf);
                    fs_set_size(file_id, len);
                    clear_screen();
                    return;
                }
            } else if (ans == 'n' || ans == 'N') {
                clear_screen();
                return;
            } else {
                str_copy(status_msg, "[ Cancelled ]");
            }
        } else if (k == KEY_CTRL_K) {
            // Cut 1 baris saat ini ke clipboard
            int start = pos;
            while (start > 0 && buf[start - 1] != '\n') start--;
            int end = pos;
            while (end < len && buf[end] != '\n') end++;
            if (end < len && buf[end] == '\n') end++;

            int cut_len = end - start;
            if (cut_len > 0 && cut_len < 255) {
                for (int i = 0; i < cut_len; i++) clipboard[i] = buf[start + i];
                clipboard[cut_len] = '\0';
                for (int i = start; i <= len - cut_len; i++) buf[i] = buf[i + cut_len];
                len -= cut_len;
                pos = start;
                modified = 1;
            }
        } else if (k == KEY_CTRL_U) {
            // Paste dari clipboard
            int clen = str_len(clipboard);
            if (clen > 0 && len + clen < MAX_DATA - 1) {
                for (int i = len; i >= pos; i--) buf[i + clen] = buf[i];
                for (int i = 0; i < clen; i++) buf[pos + i] = clipboard[i];
                len += clen;
                pos += clen;
                modified = 1;
            }
        } else if (k == '\b') {
            if (pos > 0) {
                for (int i = pos - 1; i < len; i++) buf[i] = buf[i + 1];
                pos--;
                len--;
                modified = 1;
            }
        } else if ((k == '\n' || (k >= 32 && k <= 126)) && len < MAX_DATA - 2) {
            for (int i = len; i >= pos; i--) buf[i + 1] = buf[i];
            buf[pos] = (char)k;
            pos++;
            len++;
            modified = 1;
        }
    }
}