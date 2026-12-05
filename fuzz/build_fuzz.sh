#!/usr/bin/env bash
# Build the AFL++ + ASan/UBSan harness for the menu importer.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build-fuzz
AFL_USE_ASAN=1 afl-clang-fast -std=c11 -O1 -g \
  -fsanitize=address,undefined -fno-sanitize-recover=undefined \
  -I include -c src/menu_csv.c -o build-fuzz/menu_csv.o
AFL_USE_ASAN=1 afl-clang-fast++ -std=c++17 -O1 -g \
  -fsanitize=address,undefined -fno-sanitize-recover=undefined \
  -I include \
  fuzz/fuzz_menu_import.cpp src/menu_import.cpp build-fuzz/menu_csv.o \
  -o build-fuzz/fuzz_menu_import
echo "built: build-fuzz/fuzz_menu_import"
