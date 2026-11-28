#!/usr/bin/env python3
import shutil

CYAN = "\033[96m"  # Setara VGA 0x0B (Cyan Terang)
YELLOW = "\033[93m"  # Setara VGA 0x0E (Kuning Terang)
GRAY = "\033[90m"  # Setara VGA 0x08 (Abu-abu Gelap)
WHITE = "\033[97m"  # Setara VGA 0x0F (Putih Terang)
RESET = "\033[0m"

with open("neofetch.txt", "r", encoding="utf-8") as f:
  lines = [line.rstrip("\n") for line in f if line.strip() != ""]

# Deteksi lebar terminal saat ini
term_cols = shutil.get_terminal_size(fallback=(80, 25)).columns
orig_w = max(len(r) for r in lines)
orig_h = len(lines)

# Tentukan lebar & tinggi target secara proporsional
target_w = min(orig_w, max(20, term_cols - 2))
scale_ratio = target_w / orig_w
target_h = max(4, int(round(orig_h * scale_ratio)))

scaled_lines = []
for y in range(target_h):
  src_y = min(orig_h - 1, int(y * orig_h / target_h))
  src_row = lines[src_y]
  new_row = []
  for x in range(target_w):
    src_x = min(len(src_row) - 1, int(x * orig_w / target_w))
    new_row.append(src_row[src_x])
  scaled_lines.append(("".join(new_row), src_y))

print()

# 1. Render Logo Responsive
for row_str, src_y in scaled_lines:
  colored_row = []
  for x, ch in enumerate(row_str):
    orig_x = int(x * orig_w / target_w)
    if src_y < 9 and ch in ("#", "*", "+"):
      colored_row.append(f"{CYAN}{ch}")
    elif src_y < 9 and ch == "=" and orig_x > 60:
      colored_row.append(f"{YELLOW}{ch}")
    else:
      colored_row.append(f"{GRAY}{ch}")
  print("".join(colored_row) + RESET)

# 2. Info Sistem Ringkas (OS, Host, Kernel)
print(f"\n  {CYAN}iksun@iksunOS{RESET}")
print(f"  {GRAY}-------------{RESET}")
print(f"  {CYAN}OS: {WHITE}iksunOS 0.1 x86{RESET}")
print(f"  {CYAN}Host: {WHITE}QEMU Standard PC (i440FX){RESET}")
print(f"  {CYAN}Kernel: {WHITE}iksun-kernel 0.1.0-baremetal{RESET}\n")