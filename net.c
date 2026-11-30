extern void print(const char* str);
extern unsigned char port_byte_in(unsigned short port);
extern void port_byte_out(unsigned short port, unsigned char data);
extern unsigned short port_word_in(unsigned short port);
extern void port_word_out(unsigned short port, unsigned short data);
extern unsigned int port_long_in(unsigned short port);
extern void port_long_out(unsigned short port, unsigned int data);

unsigned short rtl_io_base = 0;
unsigned char rtl_mac[6];
#define rx_buffer ((unsigned char*)0x20000)

static unsigned int pci_addr(unsigned char bus, unsigned char slot, unsigned char func, unsigned char off) {
    return 0x80000000u | ((unsigned int)bus << 16) | ((unsigned int)slot << 11)
         | ((unsigned int)func << 8) | (off & 0xFC);
}

static unsigned int pci_read32(unsigned char bus, unsigned char slot, unsigned char func, unsigned char off) {
    port_long_out(0xCF8, pci_addr(bus, slot, func, off));
    return port_long_in(0xCFC);
}

static void pci_write32(unsigned char bus, unsigned char slot, unsigned char func, unsigned char off, unsigned int val) {
    port_long_out(0xCF8, pci_addr(bus, slot, func, off));
    port_long_out(0xCFC, val);
}

static void net_print_hex16(unsigned short v) {
    const char* h = "0123456789ABCDEF";
    char buf[7];
    buf[0] = '0'; buf[1] = 'x';
    buf[2] = h[(v >> 12) & 0xF];
    buf[3] = h[(v >> 8) & 0xF];
    buf[4] = h[(v >> 4) & 0xF];
    buf[5] = h[v & 0xF];
    buf[6] = 0;
    print(buf);
}

static void net_print_hex8(unsigned char v) {
    const char* h = "0123456789ABCDEF";
    char buf[3];
    buf[0] = h[(v >> 4) & 0xF];
    buf[1] = h[v & 0xF];
    buf[2] = 0;
    print(buf);
}

int rtl8139_init() {
    port_byte_out(rtl_io_base + 0x52, 0x00);

    port_byte_out(rtl_io_base + 0x37, 0x10);
    int timeout = 1000000;
    while ((port_byte_in(rtl_io_base + 0x37) & 0x10) && timeout > 0) timeout--;
    if (timeout == 0) {
        print("RTL8139 reset timeout\n");
        return 0;
    }

    for (int i = 0; i < 6; i++) rtl_mac[i] = port_byte_in(rtl_io_base + i);

    port_long_out(rtl_io_base + 0x30, (unsigned int)rx_buffer);
    port_word_out(rtl_io_base + 0x3C, 0x0000);
    port_long_out(rtl_io_base + 0x44, 0x0F | (1 << 7));
    port_byte_out(rtl_io_base + 0x37, 0x0C);

    print("MAC: ");
    for (int i = 0; i < 6; i++) {
        net_print_hex8(rtl_mac[i]);
        if (i < 5) print(":");
    }
    print("\n");
    return 1;
}

int net_init() {
    for (unsigned char bus = 0; bus < 8; bus++) {
        for (unsigned char slot = 0; slot < 32; slot++) {
            unsigned int id = pci_read32(bus, slot, 0, 0x00);
            if (id == 0x813910EC) {
                unsigned int bar0 = pci_read32(bus, slot, 0, 0x10);
                rtl_io_base = (unsigned short)(bar0 & 0xFFFC);

                unsigned int cmd = pci_read32(bus, slot, 0, 0x04) & 0xFFFF;
                pci_write32(bus, slot, 0, 0x04, cmd | 0x05);

                print("RTL8139 found, I/O base = ");
                net_print_hex16(rtl_io_base);
                print("\n");
                return rtl8139_init();
            }
        }
    }
    print("RTL8139 not found\n");
    return 0;
}

#define tx_buffer ((unsigned char*)0x30000)
static unsigned int tx_cur = 0;
static unsigned int rx_off = 0;

int rtl8139_send(const unsigned char* data, unsigned int len) {
    if (len > 1792) return 0;
    for (unsigned int i = 0; i < len; i++) tx_buffer[i] = data[i];
    while (len < 60) tx_buffer[len++] = 0;

    port_long_out(rtl_io_base + 0x20 + tx_cur * 4, (unsigned int)tx_buffer);
    port_long_out(rtl_io_base + 0x10 + tx_cur * 4, len);

    int timeout = 1000000;
    while (timeout-- > 0) {
        if (port_long_in(rtl_io_base + 0x10 + tx_cur * 4) & (1 << 15)) break;
    }
    tx_cur = (tx_cur + 1) % 4;
    return timeout > 0;
}

// Ambil satu frame dari ring buffer. Return panjang frame, 0 kalau kosong.
unsigned int rtl8139_recv(unsigned char* out, unsigned int max) {
    if (port_byte_in(rtl_io_base + 0x37) & 0x01) return 0;

    unsigned char* hdr = rx_buffer + rx_off;
    unsigned short status = hdr[0] | (hdr[1] << 8);
    unsigned short len = hdr[2] | (hdr[3] << 8);
    unsigned int n = 0;

    if ((status & 0x01) && len > 4) {
        n = len - 4;
        if (n > max) n = max;
        for (unsigned int i = 0; i < n; i++) out[i] = hdr[4 + i];
    }

    rx_off = (rx_off + len + 4 + 3) & ~3u;
    rx_off %= 8192;
    port_word_out(rtl_io_base + 0x38, (unsigned short)(rx_off - 16));
    return n;
}

void net_test_arp() {
    unsigned char pkt[60];
    for (int i = 0; i < 60; i++) pkt[i] = 0;

    for (int i = 0; i < 6; i++) pkt[i] = 0xFF;          // tujuan: broadcast
    for (int i = 0; i < 6; i++) pkt[6 + i] = rtl_mac[i]; // sumber: MAC kita
    pkt[12] = 0x08; pkt[13] = 0x06;                      // tipe: ARP
    pkt[14] = 0x00; pkt[15] = 0x01;                      // hardware: Ethernet
    pkt[16] = 0x08; pkt[17] = 0x00;                      // protokol: IPv4
    pkt[18] = 6;    pkt[19] = 4;
    pkt[20] = 0x00; pkt[21] = 0x01;                      // operasi: request
    for (int i = 0; i < 6; i++) pkt[22 + i] = rtl_mac[i];
    pkt[28] = 10; pkt[29] = 0; pkt[30] = 2; pkt[31] = 15; // IP kita 10.0.2.15
    pkt[38] = 10; pkt[39] = 0; pkt[40] = 2; pkt[41] = 2;  // cari 10.0.2.2

    print("Sending ARP request to 10.0.2.2...\n");
    if (!rtl8139_send(pkt, 42)) {
        print("Failed to send packet\n");
        return;
    }

    unsigned char buf[1600];
    for (int tries = 0; tries < 3000000; tries++) {
        unsigned int n = rtl8139_recv(buf, sizeof(buf));
        if (n >= 42 && buf[12] == 0x08 && buf[13] == 0x06 && buf[21] == 0x02) {
            print("ARP reply! Gateway MAC: ");
            for (int i = 0; i < 6; i++) {
                net_print_hex8(buf[22 + i]);
                if (i < 5) print(":");
            }
            print("\n");
            return;
        }
    }
    print("No ARP reply\n");
}

static unsigned short net_checksum(const unsigned char* data, unsigned int len) {
    unsigned int sum = 0;
    for (unsigned int i = 0; i + 1 < len; i += 2) sum += (data[i] << 8) | data[i + 1];
    if (len & 1) sum += data[len - 1] << 8;
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    return (unsigned short)(~sum);
}

// gw_mac = MAC gateway hasil ARP
void net_ping(const unsigned char* gw_mac) {
    unsigned char pkt[74];
    for (int i = 0; i < 74; i++) pkt[i] = 0;

    // Ethernet
    for (int i = 0; i < 6; i++) pkt[i] = gw_mac[i];
    for (int i = 0; i < 6; i++) pkt[6 + i] = rtl_mac[i];
    pkt[12] = 0x08; pkt[13] = 0x00;

    // IPv4 (panjang total 60 = 20 header + 40 ICMP)
    pkt[14] = 0x45;
    pkt[16] = 0; pkt[17] = 60;
    pkt[18] = 0; pkt[19] = 1;
    pkt[22] = 64;                 // TTL
    pkt[23] = 1;                  // protokol ICMP
    pkt[26] = 10; pkt[27] = 0; pkt[28] = 2; pkt[29] = 15;  // sumber
    pkt[30] = 10; pkt[31] = 0; pkt[32] = 2; pkt[33] = 2;   // tujuan
    unsigned short ipc = net_checksum(pkt + 14, 20);
    pkt[24] = ipc >> 8; pkt[25] = ipc & 0xFF;

    // ICMP echo request
    pkt[34] = 8; pkt[35] = 0;
    pkt[38] = 0; pkt[39] = 1;     // id
    pkt[40] = 0; pkt[41] = 1;     // seq
    for (int i = 0; i < 32; i++) pkt[42 + i - 0 > 73 ? 73 : 42 + i] = 'a' + (i % 26);
    unsigned short icc = net_checksum(pkt + 34, 40);
    pkt[36] = icc >> 8; pkt[37] = icc & 0xFF;

    print("Ping 10.0.2.2...\n");
    if (!rtl8139_send(pkt, 74)) {
        print("Failed to send ping\n");
        return;
    }

    unsigned char buf[1600];
    for (int tries = 0; tries < 3000000; tries++) {
        unsigned int n = rtl8139_recv(buf, sizeof(buf));
        if (n >= 42 && buf[12] == 0x08 && buf[13] == 0x00 && buf[23] == 1 && buf[34] == 0) {
            print("Reply from 10.0.2.2: ping OK\n");
            return;
        }
    }
    print("No ping reply\n");
}

static const unsigned char net_gw_mac[6] = {0x52, 0x55, 0x0A, 0x00, 0x02, 0x02};
static unsigned char udp_pkt[14 + 20 + 8 + 512];
static unsigned short ip_id = 100;

int net_udp_send(const unsigned char* dst_ip, unsigned short src_port, unsigned short dst_port,
                 const unsigned char* data, unsigned int len) {
    if (len > 512) return 0;
    unsigned int total = 14 + 20 + 8 + len;
    for (unsigned int i = 0; i < total; i++) udp_pkt[i] = 0;

    // Ethernet
    for (int i = 0; i < 6; i++) udp_pkt[i] = net_gw_mac[i];
    for (int i = 0; i < 6; i++) udp_pkt[6 + i] = rtl_mac[i];
    udp_pkt[12] = 0x08; udp_pkt[13] = 0x00;

    // IPv4
    unsigned short ip_len = 20 + 8 + len;
    udp_pkt[14] = 0x45;
    udp_pkt[16] = ip_len >> 8; udp_pkt[17] = ip_len & 0xFF;
    ip_id++;
    udp_pkt[18] = ip_id >> 8;  udp_pkt[19] = ip_id & 0xFF;
    udp_pkt[22] = 64;
    udp_pkt[23] = 17;                                        // protokol UDP
    udp_pkt[26] = 10; udp_pkt[27] = 0; udp_pkt[28] = 2; udp_pkt[29] = 15;
    for (int i = 0; i < 4; i++) udp_pkt[30 + i] = dst_ip[i];
    unsigned short ipc = net_checksum(udp_pkt + 14, 20);
    udp_pkt[24] = ipc >> 8; udp_pkt[25] = ipc & 0xFF;

    // UDP (checksum 0 = tidak dipakai, sah untuk IPv4)
    unsigned short udp_len = 8 + len;
    udp_pkt[34] = src_port >> 8; udp_pkt[35] = src_port & 0xFF;
    udp_pkt[36] = dst_port >> 8; udp_pkt[37] = dst_port & 0xFF;
    udp_pkt[38] = udp_len >> 8;  udp_pkt[39] = udp_len & 0xFF;

    for (unsigned int i = 0; i < len; i++) udp_pkt[42 + i] = data[i];

    return rtl8139_send(udp_pkt, total);
}


static unsigned int dns_skip_name(const unsigned char* b, unsigned int pos, unsigned int n) {
    while (pos < n) {
        unsigned char l = b[pos];
        if (l == 0) return pos + 1;
        if ((l & 0xC0) == 0xC0) return pos + 2;
        pos += l + 1;
    }
    return n;
}

// Return 1 kalau berhasil, IP hasilnya ditulis ke ip_out[4]
int net_dns(const char* name, unsigned char* ip_out) {
    static const unsigned char dns_ip[4] = {10, 0, 2, 3};
    unsigned char q[300];
    unsigned int p = 0;

    // Header DNS: id 0x1234, flag recursion desired, 1 pertanyaan
    q[p++] = 0x12; q[p++] = 0x34;
    q[p++] = 0x01; q[p++] = 0x00;
    q[p++] = 0; q[p++] = 1;
    q[p++] = 0; q[p++] = 0;
    q[p++] = 0; q[p++] = 0;
    q[p++] = 0; q[p++] = 0;

    // Nama: "www.google.com" jadi 3www6google3com0
    unsigned int len_pos = p++;
    unsigned char cnt = 0;
    for (int i = 0; name[i]; i++) {
        if (p >= 270) return 0;
        if (name[i] == '.') {
            q[len_pos] = cnt;
            cnt = 0;
            len_pos = p++;
        } else {
            q[p++] = name[i];
            cnt++;
        }
    }
    q[len_pos] = cnt;
    q[p++] = 0;
    q[p++] = 0; q[p++] = 1;   // tipe A
    q[p++] = 0; q[p++] = 1;   // kelas IN

    if (!net_udp_send(dns_ip, 40000, 53, q, p)) return 0;

    unsigned char buf[1600];
    for (int tries = 0; tries < 3000000; tries++) {
        unsigned int n = rtl8139_recv(buf, sizeof(buf));
        if (n < 60) continue;
        if (buf[12] != 0x08 || buf[13] != 0x00 || buf[23] != 17) continue;
        if (buf[34] != 0 || buf[35] != 53) continue;          // dari port 53
        if (buf[42] != 0x12 || buf[43] != 0x34) continue;     // id cocok
        if (!(buf[44] & 0x80)) continue;                      // harus jawaban
        if ((buf[45] & 0x0F) != 0) return 0;                  // error DNS

        unsigned int an = (buf[48] << 8) | buf[49];
        unsigned int pos = dns_skip_name(buf, 54, n) + 4;     // lewati pertanyaan

        for (unsigned int a = 0; a < an && pos + 10 <= n; a++) {
            pos = dns_skip_name(buf, pos, n);
            unsigned int type = (buf[pos] << 8) | buf[pos + 1];
            unsigned int rdlen = (buf[pos + 8] << 8) | buf[pos + 9];
            pos += 10;
            if (type == 1 && rdlen == 4 && pos + 4 <= n) {
                for (int i = 0; i < 4; i++) ip_out[i] = buf[pos + i];
                return 1;
            }
            pos += rdlen;
        }
        return 0;
    }
    return 0;
}
