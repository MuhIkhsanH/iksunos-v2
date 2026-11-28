import subprocess
import os
import glob

for f in glob.glob("*.o") + glob.glob("cmds/*.o") + ["boot.bin", "kernel.bin", "os.img"]:
    if os.path.exists(f):
        os.remove(f)

c_files = ["kernel.c", "drivers.c", "fs.c", "nano.c"] + sorted(glob.glob("cmds/*.c"))
obj_files = ["kernel_entry.o"]

subprocess.run(["nasm", "-f", "bin", "boot.asm", "-o", "boot.bin"], check=True)
subprocess.run(["nasm", "-f", "elf32", "kernel_entry.asm", "-o", "kernel_entry.o"], check=True)

for c in c_files:
    obj = c.replace(".c", ".o")
    subprocess.run(["gcc", "-m32", "-ffreestanding", "-fno-pie", "-c", c, "-o", obj], check=True)
    obj_files.append(obj)

subprocess.run(["ld", "-m", "elf_i386", "-T", "linker.ld", "-o", "kernel.bin", *obj_files, "--oformat", "binary"], check=True)

boot_data = open("boot.bin", "rb").read()
kernel_data = open("kernel.bin", "rb").read()
print(f"[INFO] Ukuran kernel: {len(kernel_data)} bytes ({(len(kernel_data)//512)+1} sektor)")

raw_image = (boot_data + kernel_data).ljust(1474560, b"\x00")
with open("os.img", "wb") as out:
    out.write(raw_image)

subprocess.run(["qemu-system-x86_64", "-fda", "os.img"])