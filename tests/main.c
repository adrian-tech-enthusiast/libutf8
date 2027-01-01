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
 * @file main.c
 * @brief Run all unit tests of libutf8.
 */

#include <test.h>
#include "byte_order_mark_unit_tests.h"
#include "character_unit_tests.h"
#include "control_unit_tests.h"
#include "cut_unit_tests.h"

/**
 * Run every group.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int main(void) {
  static const struct unit_test_group groups[] = {
    {"the characters", run_character_unit_tests, NULL},
    {"the start and the end of a text", run_cut_unit_tests, NULL},
    {"the control characters", run_control_unit_tests, NULL},
    {"the byte-order mark", run_byte_order_mark_unit_tests, NULL},
  };
  return unit_test_run_groups(groups, sizeof(groups) / sizeof(groups[0]));
}
