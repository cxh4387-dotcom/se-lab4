// Copyright 2026 251220048 Cao Xuhang. All rights reserved.
// C-compatible entry point of the merchant menu importer. The parser is kept
// free of STL types so that it can also be verified with a formal tool.

#ifndef DELIVERY_MENU_CSV_H_
#define DELIVERY_MENU_CSV_H_

#ifdef __cplusplus
extern "C" {
#endif

enum {
  DELIVERY_CSV_NAME_MAX = 20,
  DELIVERY_CSV_CATEGORY_MAX = 16,
  DELIVERY_CSV_SPEC_MAX = 24
};

// One row of the merchant menu CSV:
//   name,category,price_cents,daily_qty,spec
typedef struct DeliveryMenuRow {
  char name[DELIVERY_CSV_NAME_MAX];
  char category[DELIVERY_CSV_CATEGORY_MAX];
  char spec[DELIVERY_CSV_SPEC_MAX];
  int price_cents;
  int daily_qty;
  int subtotal_cents;
} DeliveryMenuRow;

// Parses at most max_rows rows. Returns the number of rows written, or -1 when
// the arguments are invalid. Malformed rows are counted in *rejected.
int DeliveryParseMenuCsv(const char* csv, DeliveryMenuRow* rows, int max_rows,
                         int* rejected);

#ifdef __cplusplus
}
#endif

#endif  // DELIVERY_MENU_CSV_H_
