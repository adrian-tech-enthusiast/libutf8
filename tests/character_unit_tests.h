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
 * @file character_unit_tests.h
 * @brief The tests of a written character and of the number of characters.
 */

#ifndef CHARACTER_UNIT_TESTS_H
#define CHARACTER_UNIT_TESTS_H

#include <stddef.h>

/**
 * Write characters with one byte to four bytes, and count the characters of texts.
 *
 * @return size_t
 *   How many checks failed.
 */
size_t run_character_unit_tests(void);

#endif // CHARACTER_UNIT_TESTS_H
