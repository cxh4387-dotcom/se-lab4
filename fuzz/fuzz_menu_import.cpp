// Copyright 2026 251220048 Cao Xuhang. All rights reserved.
// libFuzzer/AFL++ harness for the merchant menu CSV importer.

#include <cstdio>
#include <string>

#include "delivery/menu_import.h"

int main(int argc, char** argv) {
  if (argc < 2) {
    return 1;
  }
  FILE* file = std::fopen(argv[1], "rb");
  if (file == nullptr) {
    return 1;
  }
  std::string data;
  char buffer[1024];
  std::size_t read = 0;
  while ((read = std::fread(buffer, 1, sizeof(buffer), file)) > 0) {
    data.append(buffer, read);
    if (data.size() > 8192) {
      break;  // Keep the input bounded so that AFL explores the parser.
    }
  }
  std::fclose(file);

  const delivery::MenuImportReport report = delivery::ParseMenuCsv(data);
  std::printf("accepted=%d rejected=%d errors=%zu\n", report.accepted,
              report.rejected, report.errors.size());
  return 0;
}
