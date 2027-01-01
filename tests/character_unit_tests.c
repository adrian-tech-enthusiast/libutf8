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
 * @file character_unit_tests.c
 * @brief The tests of a written character and of the number of characters.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include <test_arrays.h>
#include "../include/utf8.h"
#include "character_unit_tests.h"

/**
 * Room for the name of a case: a number in Unicode.
 */
#define NAME_SIZE 32

/**
 * One character and its bytes.
 */
struct character_case {

  /**
   * The number of the character in Unicode.
   *
   * @var uint32_t character.
   */
  uint32_t character;

  /**
   * The number of its bytes, or 0 when the number is no character.
   *
   * @var size_t size.
   */
  size_t size;

  /**
   * Its bytes, worked out by hand.
   *
   * @var const char *bytes.
   */
  const char *bytes;
};

/**
 * Check what is written for one character, and that the bytes after it stay as they were.
 *
 * @param const struct character_case *expected
 *   The character and its bytes.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_character(const struct character_case *expected) {
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "the number 0x%X", (unsigned int)expected->character);
  unit_test_begin_case(name);
  char bytes[UTF8_CHARACTER_SIZE + 1];
  unit_test_mark_bytes(bytes, sizeof(bytes));
  size_t size = utf8_write_character(expected->character, bytes);
  size_t failure_count = unit_test_size("the number of bytes", size, expected->size);
  size_t changed_count = unit_test_count_changed_bytes(&bytes[expected->size], sizeof(bytes) - expected->size);
  failure_count += unit_test_size("no byte behind them has changed", changed_count, 0);
  int difference = memcmp(bytes, expected->bytes, expected->size);
  failure_count += unit_test_report("utf8_write_character()", "the bytes are right", difference == 0);
  unit_test_end_case();
  return failure_count;
}

/**
 * Check both sides of each limit, a character between the limits for each number of bytes, and the
 * numbers that are no characters.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_characters(void) {
  static const struct character_case cases[] = {
    {0x0, 1, "\x00"},
    {0x41, 1, "\x41"},
    {0x7F, 1, "\x7F"},
    {0x80, 2, "\xC2\x80"},
    {0xE9, 2, "\xC3\xA9"},
    {0x7FF, 2, "\xDF\xBF"},
    {0x800, 3, "\xE0\xA0\x80"},
    {0x20AC, 3, "\xE2\x82\xAC"},
    {0xD7FF, 3, "\xED\x9F\xBF"},
    {0xD800, 0, ""},
    {0xDC00, 0, ""},
    {0xDFFF, 0, ""},
    {0xE000, 3, "\xEE\x80\x80"},
    {0xFFFF, 3, "\xEF\xBF\xBF"},
    {0x10000, 4, "\xF0\x90\x80\x80"},
    {0x1F600, 4, "\xF0\x9F\x98\x80"},
    {0x10FFFF, 4, "\xF4\x8F\xBF\xBF"},
    {0x110000, 0, ""},
    {UINT32_MAX, 0, ""},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_character(&cases[i]);
  }
  size_t size = utf8_write_character('A', NULL);
  return failure_count + unit_test_size("a character without a place for its bytes", size, 0);
}

/**
 * Check a word that is written one character after the other.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_word(void) {
  static const uint32_t characters[] = {'c', 'a', 'f', 0xE9, ' ', 0x20AC};
  char text[sizeof(characters) / sizeof(characters[0]) * UTF8_CHARACTER_SIZE + 1] = "";
  size_t length = 0;
  for (size_t i = 0; i < sizeof(characters) / sizeof(characters[0]); i++) {
    length += utf8_write_character(characters[i], &text[length]);
  }
  return unit_test_text("six characters one after the other", text, "caf\xC3\xA9 \xE2\x82\xAC");
}

/**
 * A text, and how many characters it has.
 */
struct count_case {

  /**
   * What the text holds.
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
   * The number of its characters.
   *
   * @var size_t count.
   */
  size_t count;
};

/**
 * Check the number of characters of some texts.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_counts(void) {
  static const struct count_case cases[] = {
    {"no text", NULL, 0},
    {"an empty text", "", 0},
    {"three letters", "abc", 3},
    {"characters of 1, 2, 3 and 4 bytes", "a\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80", 4},
    {"a letter, and an accent that is a character of its own", "e\xCC\x81", 2},
    {"a following byte that begins nothing", "\xA9" "a", 1},
  };
  size_t failure_count = 0;
  unit_test_begin_case("utf8_count_characters()");
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    size_t count = utf8_count_characters(cases[i].text);
    failure_count += unit_test_size(cases[i].name, count, cases[i].count);
  }
  unit_test_end_case();
  return failure_count;
}

/** {@inheritdoc} */
size_t run_character_unit_tests(void) {
  size_t failure_count = check_characters();
  failure_count += check_word();
  failure_count += check_counts();
  return failure_count;
}
