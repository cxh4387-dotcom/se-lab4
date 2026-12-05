// Copyright 2026 251220048 Cao Xuhang. All rights reserved.

#include "delivery/menu_import.h"

#include <string>
#include <vector>

#include "delivery/menu_csv.h"

namespace delivery {
namespace {

constexpr std::size_t kMaxCsvBytes = 4096;
constexpr int kMaxRows = 16;

}  // namespace

MenuImportReport ParseMenuCsv(const std::string& csv) {
  MenuImportReport report;
  if (csv.size() > kMaxCsvBytes) {
    report.errors.push_back("菜单文件超过 4096 字节，请拆分后导入");
    return report;
  }

  std::vector<DeliveryMenuRow> buffer(kMaxRows);
  int rejected = 0;
  const int count =
      DeliveryParseMenuCsv(csv.c_str(), buffer.data(), kMaxRows, &rejected);
  report.rejected = rejected;
  if (count < 0) {
    report.errors.push_back("菜单 CSV 解析失败");
    return report;
  }

  for (int index = 0; index < count; ++index) {
    MenuImportRow row;
    row.name = buffer[index].name;
    row.category = buffer[index].category;
    row.spec = buffer[index].spec;
    row.price = buffer[index].price_cents;
    row.daily_qty = buffer[index].daily_qty;
    report.rows.push_back(row);
    report.total_value += buffer[index].subtotal_cents;
    report.accepted += 1;
  }

  if (report.accepted == 0) {
    report.errors.push_back(rejected > 0 ? "所有行都不合法"
                                         : "菜单文件没有可导入的数据");
  }
  return report;
}

}  // namespace delivery
