// Copyright 2026 251220048 Cao Xuhang. All rights reserved.
// One end-to-end integration test that crosses seven modules: Auth, Catalog
// (including the new menu importer), Cart, Order, Delivery, Stats and Audit.

#include <gtest/gtest.h>

#include <string>

#include "delivery/services.h"
#include "tests/test_fixture.h"

namespace delivery {
namespace {

using test::TestContext;

TEST(IntegrationTest, MenuImportToDeliveryLifecycle) {
  TestContext context;
  const auto world = context.Seed();

  // Catalog: the merchant imports two rows through the new batch importer.
  const MenuImportReport imported = context.catalog.ImportMenu(
      world.merchant, world.shop.id,
      "牛肉面,面食,1800,20,大份\n酸梅汤,饮品,500,50,中杯\n");
  ASSERT_EQ(imported.accepted, 2);
  ASSERT_TRUE(imported.errors.empty());

  // Catalog: querying the shop returns the two seeded and two imported dishes.
  Dish noodle;
  bool found = false;
  for (const DishView& view : context.catalog.ListShopDishes(world.shop.id)) {
    if (view.dish.name == "牛肉面") {
      noodle = view.dish;
      found = true;
    }
  }
  ASSERT_TRUE(found);
  EXPECT_EQ(context.catalog.ListShopDishes(world.shop.id).size(), 4u);

  // Cart + Order: two bowls of noodles are ordered and submitted.
  context.cart.AddItem(world.customer, noodle.id, 2);
  const Order order =
      context.orders.Submit(world.customer, context.Request("key-integration"));
  EXPECT_EQ(order.total, 3600);
  EXPECT_EQ(context.catalog.GetStock(noodle.id).Remaining(), 18);

  // Order + Delivery: the full fulfilment chain.
  context.orders.Accept(world.merchant, order.order_no);
  context.orders.MarkReady(world.merchant, order.order_no);
  const DeliveryTask task =
      context.delivery.Assign(world.admin, order.order_no, world.rider.id);
  context.delivery.AcceptTask(world.rider, task.id);
  context.delivery.PickUp(world.rider, task.id);
  context.delivery.Deliver(world.rider, task.id);
  context.orders.ConfirmReceipt(world.customer, order.order_no);

  // Order view: all modules agree on the final state.
  const OrderView view = context.orders.Get(world.admin, order.order_no);
  EXPECT_EQ(view.order.status, OrderStatus::kCompleted);
  ASSERT_TRUE(view.delivery.has_value());
  EXPECT_EQ(view.delivery->status, DeliveryStatus::kDelivered);
  ASSERT_TRUE(view.refund.has_value() == false);

  // Stats: the completed order contributes its full amount once.
  const ShopDailyStats daily = context.stats.DailyOfShop(
      world.merchant, world.shop.id, ToDateKey(context.clock.Now()));
  EXPECT_EQ(daily.completed, 1);
  EXPECT_EQ(daily.order_count, 1);
  EXPECT_EQ(daily.revenue, order.total);

  // Audit: every step above produced a traceable log entry.
  const std::vector<LogEntry> logs =
      context.audit.Query(world.admin, std::nullopt, std::nullopt,
                          std::nullopt, std::nullopt);
  EXPECT_GE(logs.size(), 8u);
}

}  // namespace
}  // namespace delivery
