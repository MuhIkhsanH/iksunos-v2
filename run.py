import subprocess
import os
import glob
import sys

IMAGE = "os.img"
IMAGE_SIZE = 64 * 1024 * 1024
KERNEL_OFFSET = 0x1000
MAX_KERNEL_SIZE = 48 * 512

def compile_file(command):
    subprocess.run(command, check=True)

print("[BUILD] Membersihkan file sementara...")

for f in glob.glob("*.o") + glob.glob("cmds/*.o"):
    if os.path.exists(f):
        os.remove(f)

for f in ["boot.bin", "kernel.bin"]:
    if os.path.exists(f):
        os.remove(f)

print("[BUILD] Merakit bootloader...")
compile_file([
    "nasm", "-f", "bin",
    "boot.asm", "-o", "boot.bin"
])

boot_data = open("boot.bin", "rb").read()

if len(boot_data) != 512:
    sys.exit("[ERROR] Bootloader harus tepat 512 byte!")

if boot_data[510:512] != b"\x55\xaa":
    sys.exit("[ERROR] Boot signature tidak valid!")

print("[BUILD] Merakit kernel entry & IDT...")
compile_file([
    "nasm", "-f", "elf32",
    "kernel_entry.asm", "-o", "kernel_entry.o"
])
compile_file([
    "nasm", "-f", "elf32",
    "idt.asm", "-o", "idt.o"
])

c_files = [
    "kernel.c",
    "drivers.c",
    "fs.c",
    "memory.c",
    "nano.c",
    "timer.c",
    "net.c"
] + sorted(glob.glob("cmds/*.c"))

obj_files = ["kernel_entry.o", "idt.o"]

for source in c_files:
    obj = source.replace(".c", ".o")
    print("[BUILD]", source)

    compile_file([
        "gcc", "-m32",
        "-ffreestanding",
        "-fno-pie",
        "-Os",
        "-c", source,
        "-o", obj
    ])

    obj_files.append(obj)

print("[BUILD] Menghubungkan kernel...")

compile_file([
    "ld", "-m", "elf_i386",
    "-T", "linker.ld",
    "-o", "kernel.bin",
    *obj_files,
    "--oformat", "binary"
])

kernel_data = open("kernel.bin", "rb").read()

if len(kernel_data) > MAX_KERNEL_SIZE:
    sys.exit("[ERROR] Kernel melebihi kapasitas 32 sektor!")

print("[INFO] Kernel:", len(kernel_data), "bytes")

if not os.path.exists(IMAGE):
    print("[INFO] Membuat disk baru 64 MiB...")
    with open(IMAGE, "wb") as disk:
        disk.truncate(IMAGE_SIZE)

if os.path.getsize(IMAGE) < IMAGE_SIZE:
    print("[INFO] Memperbesar disk...")
    with open(IMAGE, "r+b") as disk:
        disk.truncate(IMAGE_SIZE)

print("[UPDATE] Memperbarui bootloader dan kernel...")

with open(IMAGE, "r+b") as disk:
    disk.seek(0)
    disk.write(boot_data)

    disk.seek(512)
    disk.write(kernel_data)

    padding = MAX_KERNEL_SIZE - len(kernel_data)
    disk.write(b"\x00" * padding)

print("[SUCCESS] Build selesai.")
print("[INFO] Data disk setelah area kernel tidak diubah.")
print("[INFO] Jalankan: python3 run_memory.py")