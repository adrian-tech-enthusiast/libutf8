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
 * @file control_unit_tests.h
 * @brief The tests of control characters.
 */

#ifndef CONTROL_UNIT_TESTS_H
#define CONTROL_UNIT_TESTS_H

#include <stddef.h>

/**
 * Look for each control character, and replace them in texts.
 *
 * @return size_t
 *   How many checks failed.
 */
size_t run_control_unit_tests(void);

#endif // CONTROL_UNIT_TESTS_H
