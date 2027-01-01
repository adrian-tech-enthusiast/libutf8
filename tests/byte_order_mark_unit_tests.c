/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file byte_order_mark_unit_tests.c
 * @brief The tests of the byte-order mark.
 */

#include <stddef.h>
#include <stdint.h>
#include <test.h>
#include "../include/utf8.h"
#include "byte_order_mark_unit_tests.h"

/**
 * A text that may begin with a byte-order mark.
 */
struct mark_case {

  /**
   * What the text is.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The most bytes to look at.
   *
   * @var size_t most_bytes.
   */
  size_t most_bytes;

  /**
   * How many bytes the mark has.
   *
   * @var size_t length.
   */
  size_t length;
};

/**
 * Two bytes of the mark at the end of an array, so that the address sanitizer sees a read of a
 * third one.
 */
static const char two_bytes[2] = {'\xEF', '\xBB'};

/** {@inheritdoc} */
size_t run_byte_order_mark_unit_tests(void) {
  static const struct mark_case cases[] = {
    {"a mark in front of a text", "\xEF\xBB\xBF" "id", SIZE_MAX, 3},
    {"a mark alone", "\xEF\xBB\xBF", 3, 3},
    {"a mark of which only two bytes may be read", "\xEF\xBB\xBF", 2, 0},
    {"two bytes without a closing zero byte", two_bytes, 2, 0},
    {"a text that ends in the mark", "\xEF\xBB", SIZE_MAX, 0},
    {"a text whose third byte is another one", "\xEF\xBB\xBE", SIZE_MAX, 0},
    {"a mark behind a letter", "a\xEF\xBB\xBF", SIZE_MAX, 0},
    {"an empty text", "", SIZE_MAX, 0},
    {"no text", NULL, 3, 0},
  };
  size_t failure_count = 0;
  unit_test_begin_case("utf8_measure_byte_order_mark()");
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    size_t length = utf8_measure_byte_order_mark(cases[i].text, cases[i].most_bytes);
    failure_count += unit_test_size(cases[i].name, length, cases[i].length);
  }
  unit_test_end_case();
  return failure_count;
}
