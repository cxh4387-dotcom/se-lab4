// Copyright 2026 251220048 Cao Xuhang. All rights reserved.
// Unit tests for the merchant menu importer. The cases cover every branch of
// DeliveryParseMenuCsv and the wrapper, including the malformed inputs that
// crashed the first implementation.

#include <gtest/gtest.h>

#include <string>

#include "delivery/menu_import.h"
#include "delivery/services.h"
#include "tests/test_fixture.h"

namespace delivery {
namespace {

TEST(MenuImportTest, ParsesSingleRow) {
  const MenuImportReport report =
      ParseMenuCsv("宫保鸡丁,热菜,3200,20,微辣\n");

  ASSERT_EQ(report.accepted, 1);
  ASSERT_EQ(report.rows.size(), 1u);
  EXPECT_EQ(report.rows[0].name, "宫保鸡丁");
  EXPECT_EQ(report.rows[0].category, "热菜");
  EXPECT_EQ(report.rows[0].spec, "微辣");
  EXPECT_EQ(report.rows[0].price, 3200);
  EXPECT_EQ(report.rows[0].daily_qty, 20);
  EXPECT_EQ(report.total_value, 64000);
  EXPECT_EQ(report.rejected, 0);
  EXPECT_TRUE(report.errors.empty());
}

TEST(MenuImportTest, ParsesMultipleRowsAndTotals) {
  const MenuImportReport report = ParseMenuCsv(
      "鱼香肉丝,热菜,2800,15,不辣\n"
      "米饭,主食,300,100,大份\n");

  ASSERT_EQ(report.accepted, 2);
  EXPECT_EQ(report.total_value, 2800 * 15 + 300 * 100);
  EXPECT_EQ(report.rows[1].name, "米饭");
}

TEST(MenuImportTest, AllowsEmptySpec) {
  const MenuImportReport report = ParseMenuCsv("可乐,饮品,500,10,\n");

  ASSERT_EQ(report.accepted, 1);
  EXPECT_TRUE(report.rows[0].spec.empty());
}

TEST(MenuImportTest, HandlesCrlfAndBlankLines) {
  const MenuImportReport report =
      ParseMenuCsv("\r\n米饭,主食,300,100,大份\r\n\r\n");

  ASSERT_EQ(report.accepted, 1);
  EXPECT_EQ(report.rows[0].name, "米饭");
  EXPECT_EQ(report.rows[0].spec, "大份");
  EXPECT_EQ(report.rejected, 0);
}

TEST(MenuImportTest, AcceptsLineWithoutTrailingNewline) {
  const MenuImportReport report = ParseMenuCsv("米饭,主食,300,100,大份");

  ASSERT_EQ(report.accepted, 1);
  EXPECT_EQ(report.rows[0].name, "米饭");
}

TEST(MenuImportTest, RejectsZeroPrice) {
  const MenuImportReport report = ParseMenuCsv("米饭,主食,0,10,大份\n");

  EXPECT_EQ(report.accepted, 0);
  EXPECT_EQ(report.rejected, 1);
  EXPECT_FALSE(report.errors.empty());
}

TEST(MenuImportTest, RejectsNegativeQuantity) {
  const MenuImportReport report = ParseMenuCsv("米饭,主食,300,-1,大份\n");

  EXPECT_EQ(report.accepted, 0);
  EXPECT_EQ(report.rejected, 1);
}

TEST(MenuImportTest, RejectsMissingFieldsWithoutCrashing) {
  const MenuImportReport report = ParseMenuCsv("米饭,主食\n");

  EXPECT_EQ(report.accepted, 0);
  EXPECT_EQ(report.rejected, 1);
  EXPECT_FALSE(report.errors.empty());
}

TEST(MenuImportTest, RejectsTooLongNameWithoutOverflow) {
  const std::string name(30, 'A');
  const MenuImportReport report =
      ParseMenuCsv(name + ",热菜,1000,10,微辣\n");

  EXPECT_EQ(report.accepted, 0);
  EXPECT_EQ(report.rejected, 1);
}

TEST(MenuImportTest, AcceptsNameAtCapacity) {
  const std::string name(19, 'A');
  const MenuImportReport report =
      ParseMenuCsv(name + ",热菜,1000,10,微辣\n");

  EXPECT_EQ(report.accepted, 1);
  EXPECT_EQ(report.rows[0].name, name);
}

TEST(MenuImportTest, RejectsTooManyRowsButKeepsFirstSixteen) {
  std::string csv;
  for (int index = 0; index < 20; ++index) {
    csv += "菜品" + std::to_string(index) + ",热菜,1000,10,微辣\n";
  }
  const MenuImportReport report = ParseMenuCsv(csv);

  EXPECT_EQ(report.accepted, 16);
  EXPECT_EQ(report.rejected, 4);
}

TEST(MenuImportTest, RejectsIntegerOverflowInSubtotal) {
  const MenuImportReport report =
      ParseMenuCsv("菜品,热菜,2000000000,2,微辣\n");

  EXPECT_EQ(report.accepted, 0);
  EXPECT_EQ(report.rejected, 1);
}

TEST(MenuImportTest, RejectsNonNumericPrice) {
  const MenuImportReport report = ParseMenuCsv("菜品,热菜,abc,10,微辣\n");

  EXPECT_EQ(report.accepted, 0);
  EXPECT_EQ(report.rejected, 1);
}

TEST(MenuImportTest, RejectsOversizedFileWithoutLeaking) {
  const std::string csv(5000, 'A');
  const MenuImportReport report = ParseMenuCsv(csv);

  EXPECT_EQ(report.accepted, 0);
  ASSERT_FALSE(report.errors.empty());
  EXPECT_NE(report.errors[0].find("4096"), std::string::npos);
}

TEST(MenuImportTest, EmptyInputReportsAnError) {
  const MenuImportReport report = ParseMenuCsv("");

  EXPECT_EQ(report.accepted, 0);
  EXPECT_FALSE(report.errors.empty());
}

TEST(MenuImportTest, ImportMenuPersistsEveryValidRow) {
  test::TestContext context;
  const auto world = context.Seed();

  const MenuImportReport report = context.catalog.ImportMenu(
      world.merchant, world.shop.id,
      "牛肉面,面食,1800,20,大份\n酸梅汤,饮品,500,50,中杯\n");

  EXPECT_EQ(report.accepted, 2);
  EXPECT_TRUE(report.errors.empty());
  EXPECT_EQ(context.catalog.ListShopDishes(world.shop.id).size(), 4u);
}

}  // namespace
}  // namespace delivery
