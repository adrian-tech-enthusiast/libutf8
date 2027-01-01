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
 * @file cut_unit_tests.h
 * @brief The tests of the start and the end of a text.
 */

#ifndef CUT_UNIT_TESTS_H
#define CUT_UNIT_TESTS_H

#include <stddef.h>

/**
 * Cut texts at each length.
 *
 * @return size_t
 *   How many checks failed.
 */
size_t run_cut_unit_tests(void);

#endif // CUT_UNIT_TESTS_H
