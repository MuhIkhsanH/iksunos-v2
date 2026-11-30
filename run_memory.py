import os
import subprocess
import sys

IMAGE = "os.img"
IMAGE_SIZE = 64 * 1024 * 1024
RAM_SIZE = "256M"

if not os.path.exists(IMAGE):
    print("[INFO] Membuat disk iksunOS 64 MiB...")
    with open(IMAGE, "wb") as disk:
        disk.truncate(IMAGE_SIZE)

if os.path.getsize(IMAGE) < IMAGE_SIZE:
    print("[INFO] Memperbesar disk...")
    with open(IMAGE, "r+b") as disk:
        disk.truncate(IMAGE_SIZE)

print("[INFO] Menjalankan iksunOS dengan persistent disk...")
print("[INFO] Image:", IMAGE)
print("[INFO] Kapasitas Disk:", os.path.getsize(IMAGE), "bytes")
print("[INFO] Kapasitas RAM :", RAM_SIZE)

subprocess.run([
    "qemu-system-i386",
    "-m", RAM_SIZE,
    "-drive", "file=os.img,format=raw,if=ide",
    "-boot", "c",
    "-netdev", "user,id=net0",
    "-device", "rtl8139,netdev=net0",
    "-object", "filter-dump,id=f1,netdev=net0,file=net.pcap"
], check=True)