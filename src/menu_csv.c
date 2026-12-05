// Copyright 2026 251220048 Cao Xuhang. All rights reserved.
// C implementation of the merchant menu CSV parser. Kept in C so that the
// same translation unit can be checked by a bounded model checker.

#include "delivery/menu_csv.h"

#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

// Parses a positive decimal int without relying on atoi's undefined overflow.
static int ParsePositiveInt(const char* begin, size_t length, int* out) {
  if (length == 0 || length > 10) {
    return 0;
  }
  long long value = 0;
  for (size_t index = 0; index < length; ++index) {
    if (begin[index] < '0' || begin[index] > '9') {
      return 0;
    }
    value = value * 10 + (begin[index] - '0');
    if (value > INT_MAX) {
      return 0;
    }
  }
  if (value <= 0) {
    return 0;
  }
  *out = (int)value;
  return 1;
}

// Splits one line into five fields. The first four must be terminated by a
// comma; the fifth field is the rest of the line and may be empty.
static int SplitLine(const char* line, size_t line_length,
                     const char* fields[5], size_t lengths[5]) {
  const char* cursor = line;
  size_t remaining = line_length;
  for (int index = 0; index < 4; ++index) {
    const char* comma = (const char*)memchr(cursor, ',', remaining);
    if (comma == NULL) {
      return 0;
    }
    fields[index] = cursor;
    lengths[index] = (size_t)(comma - cursor);
    remaining -= lengths[index] + 1;
    cursor = comma + 1;
  }
  fields[4] = cursor;
  lengths[4] = remaining;
  return 1;
}

int DeliveryParseMenuCsv(const char* csv, DeliveryMenuRow* rows, int max_rows,
                         int* rejected) {
  if (csv == NULL || rows == NULL || rejected == NULL || max_rows <= 0) {
    return -1;
  }
  *rejected = 0;

  int count = 0;
  const char* line = csv;
  while (*line != '\0') {
    const char* newline = strchr(line, '\n');
    size_t line_length =
        (newline == NULL) ? strlen(line) : (size_t)(newline - line);
    if (line_length > 0 && line[line_length - 1] == '\r') {
      line_length -= 1;
    }
    if (line_length > 0) {
      const char* fields[5];
      size_t lengths[5];
      int price = 0;
      int qty = 0;
      int valid = SplitLine(line, line_length, fields, lengths);
      if (valid) {
        const size_t name_capacity = DELIVERY_CSV_NAME_MAX;
        const size_t category_capacity = DELIVERY_CSV_CATEGORY_MAX;
        const size_t spec_capacity = DELIVERY_CSV_SPEC_MAX;
        valid = lengths[0] > 0 && lengths[0] + 1 <= name_capacity &&
                lengths[1] > 0 && lengths[1] + 1 <= category_capacity &&
                lengths[4] + 1 <= spec_capacity &&
                ParsePositiveInt(fields[2], lengths[2], &price) &&
                ParsePositiveInt(fields[3], lengths[3], &qty);
      }
      if (!valid || count >= max_rows) {
        *rejected += 1;
      } else {
        const long long subtotal = (long long)price * qty;
        if (subtotal > INT_MAX) {
          *rejected += 1;
        } else {
          DeliveryMenuRow* row = &rows[count];
          memcpy(row->name, fields[0], lengths[0]);
          row->name[lengths[0]] = '\0';
          memcpy(row->category, fields[1], lengths[1]);
          row->category[lengths[1]] = '\0';
          if (lengths[4] > 0) {
            memcpy(row->spec, fields[4], lengths[4]);
          }
          row->spec[lengths[4]] = '\0';
          row->price_cents = price;
          row->daily_qty = qty;
          row->subtotal_cents = (int)subtotal;
          count += 1;
        }
      }
    }
    if (newline == NULL) {
      break;
    }
    line = newline + 1;
  }
  return count;
}
