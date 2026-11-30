
volatile unsigned int timer_ticks = 0;

extern void idt_setup_and_load();
extern void port_byte_out(unsigned short port, unsigned char data);

static void pic_remap() {
    port_byte_out(0x20, 0x11);
    port_byte_out(0xA0, 0x11);
    port_byte_out(0x21, 0x20); // Master PIC offset 32 (0x20)
    port_byte_out(0xA1, 0x28); // Slave PIC offset 40 (0x28)
    port_byte_out(0x21, 0x04);
    port_byte_out(0xA1, 0x02);
    port_byte_out(0x21, 0x01);
    port_byte_out(0xA1, 0x01);
    // Hanya aktifkan IRQ0 (Timer), mask IRQ lain dulu agar keyboard polling aman
    port_byte_out(0x21, 0xFE);
    port_byte_out(0xA1, 0xFF);
}

void timer_handler() {
    timer_ticks++;
    port_byte_out(0x20, 0x20); // Kirim EOI ke Master PIC
}

void timer_init() {
    pic_remap();

    // Atur PIT Channel 0 ke ~100 Hz (1193180 / 100 = 11931)
    unsigned int divisor = 1193180 / 100;
    port_byte_out(0x43, 0x36);
    port_byte_out(0x40, (unsigned char)(divisor & 0xFF));
    port_byte_out(0x40, (unsigned char)((divisor >> 8) & 0xFF));

    idt_setup_and_load();
    __asm__ __volatile__("sti");
}