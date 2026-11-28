#!/usr/bin/env python3
import os
import sys

# Ekstensi & folder hasil build yang diabaikan biar rapi
IGNORE_EXTS = {".o", ".bin", ".img"}
IGNORE_DIRS = {"__pycache__", ".git"}


def print_tree(dir_path, prefix=""):
  try:
    entries = os.listdir(dir_path)
  except PermissionError:
    print(f"{prefix}[Permission Denied]")
    return

  filtered = []
  for name in entries:
    full_path = os.path.join(dir_path, name)
    if os.path.isdir(full_path):
      if name not in IGNORE_DIRS:
        filtered.append((name, True))
    else:
      _, ext = os.path.splitext(name)
      if ext not in IGNORE_EXTS:
        filtered.append((name, False))

  # Urutkan: folder di atas, lalu urut abjad
  filtered.sort(key=lambda item: (not item[1], item[0].lower()))

  for idx, (name, is_dir) in enumerate(filtered):
    is_last = idx == len(filtered) - 1
    connector = "└── " if is_last else "├── "
    display_name = f"{name}/" if is_dir else name
    print(f"{prefix}{connector}{display_name}")

    if is_dir:
      extension = "    " if is_last else "│   "
      print_tree(os.path.join(dir_path, name), prefix + extension)


if __name__ == "__main__":
  target = sys.argv[1] if len(sys.argv) > 1 else "."
  root_label = os.path.basename(os.path.abspath(target))
  print(f"{root_label}/")
  print_tree(target)