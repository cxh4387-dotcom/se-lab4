// Copyright 2026 251220048 Cao Xuhang. All rights reserved.
// Merchant menu import: turns a CSV export of the shop back office into rows
// that CatalogService can persist as dishes.

#ifndef DELIVERY_MENU_IMPORT_H_
#define DELIVERY_MENU_IMPORT_H_

#include <string>
#include <vector>

#include "delivery/common.h"

namespace delivery {

struct MenuImportRow {
  std::string name;
  std::string category;
  std::string spec;
  Money price = 0;
  int daily_qty = 0;
};

struct MenuImportReport {
  std::vector<MenuImportRow> rows;
  std::vector<std::string> errors;
  Money total_value = 0;
  int accepted = 0;
  int rejected = 0;
};

// Parses a UTF-8 CSV document with the header-less format
//   name,category,price_cents,daily_qty,spec
// Valid rows are returned in rows; malformed rows are counted in rejected and
// explained in errors.
MenuImportReport ParseMenuCsv(const std::string& csv);

}  // namespace delivery

#endif  // DELIVERY_MENU_IMPORT_H_
