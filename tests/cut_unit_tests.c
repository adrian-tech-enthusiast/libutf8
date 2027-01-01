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
 * @file cut_unit_tests.c
 * @brief The tests of the start and the end of a text.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include <test_arrays.h>
#include "../include/utf8.h"
#include "cut_unit_tests.h"

/**
 * For how many lengths a case has an answer: from 0 to one more than its text has bytes.
 */
#define LENGTH_COUNT 8

/**
 * Room for the name of a check: some words and a length.
 */
#define NAME_SIZE 48

/**
 * A text that is cut at each length.
 */
struct cut_case {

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
   * The answer for each length: how many bytes the start has, or where the end begins.
   *
   * @var size_t answers[LENGTH_COUNT].
   */
  size_t answers[LENGTH_COUNT];
};

/**
 * Measure the start of a text in an array that ends with the last byte which may be read. So the
 * address sanitizer sees a read behind it.
 *
 * @param const char *text
 *   The text.
 * @param size_t most_bytes
 *   The most bytes of the start: at most one more than the text has.
 *
 * @return size_t
 *   What utf8_measure_start() gives.
 */
static size_t measure_closed_start(const char *text, size_t most_bytes) {
  char room[LENGTH_COUNT];
  unit_test_mark_bytes(room, sizeof(room));
  char *copy = &room[sizeof(room) - most_bytes];
  memcpy(copy, text, most_bytes);
  return utf8_measure_start(copy, most_bytes);
}

/**
 * Check the start of one text for each length, from none to one more than it has.
 *
 * @param const struct cut_case *expected
 *   The text, and how long each start is.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_start(const struct cut_case *expected) {
  size_t failure_count = 0;
  size_t text_length = strlen(expected->text);
  unit_test_begin_case(expected->name);
  for (size_t length = 0; length <= text_length + 1; length++) {
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "the start of %zu bytes", length);
    size_t start_length = measure_closed_start(expected->text, length);
    failure_count += unit_test_size(name, start_length, expected->answers[length]);
  }
  unit_test_end_case();
  return failure_count;
}

/**
 * Check the starts of texts whose characters have one byte to four bytes. What isn't UTF-8 is
 * counted as it is.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_starts(void) {
  static const struct cut_case cases[] = {
    {"an empty text", "", {0, 0}},
    {"characters of one byte", "a/bc", {0, 1, 2, 3, 4, 4}},
    {"a character of two bytes", "a\xC3\xA9" "b", {0, 1, 1, 3, 4, 4}},
    {"a character of three bytes", "a\xE2\x82\xAC" "b", {0, 1, 1, 1, 4, 5, 5}},
    {"a character of four bytes", "a\xF0\x9F\x98\x80" "b", {0, 1, 1, 1, 1, 5, 6, 6}},
    {"two characters of several bytes, the first without room", "\xC3\xA9\xE2\x82\xAC", {0, 0, 2, 2, 2, 5, 5}},
    {"a text that was cut before", "a\xE2\x82", {0, 1, 1, 1, 1}},
    {"a text of Latin-1, whose last letter begins a character of UTF-8", "caf\xE9", {0, 1, 2, 3, 3, 3}},
    {"a text that begins with following bytes", "\xA9\xA9" "b", {0, 1, 2, 3, 3}},
    {"a following byte behind a whole character", "a\xA9", {0, 1, 2, 2}},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_start(&cases[i]);
  }

  // The array isn't const, so that gcc looks at its size and warns of a limit that is larger.
  char whole[] = "caf\xC3\xA9";
  size_t whole_length = utf8_measure_start(whole, SIZE_MAX);
  failure_count += unit_test_size("the start of a text without a limit is the whole text", whole_length, 5);
  size_t missing_length = utf8_measure_start(NULL, 3);
  return failure_count + unit_test_size("the start of no text", missing_length, 0);
}

/**
 * Check that the byte in front of a text changes nothing. The text is a byte that follows another
 * one, so the search for its first byte goes back to the start.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_byte_in_front(void) {
  static const char behind_following_byte[] = "\xA9\xA9";
  size_t length = utf8_measure_start(&behind_following_byte[1], 1);
  size_t failure_count = unit_test_size("the start of a text behind a following byte", length, 1);
  static const char behind_first_byte[] = "\xF0\xA9";
  length = utf8_measure_start(&behind_first_byte[1], 1);
  return failure_count + unit_test_size("the start of a text behind a first byte", length, 1);
}

/**
 * Check the end of one text for each length, from none to one more than it has.
 *
 * @param const struct cut_case *expected
 *   The text, and where each end begins.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_end(const struct cut_case *expected) {
  size_t failure_count = 0;
  size_t text_length = strlen(expected->text);
  unit_test_begin_case(expected->name);
  for (size_t length = 0; length <= text_length + 1; length++) {
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "the end of %zu bytes", length);
    const char *end = utf8_find_end(expected->text, length);
    failure_count += unit_test_size(name, (size_t)(end - expected->text), expected->answers[length]);
  }
  unit_test_end_case();
  return failure_count;
}

/**
 * Check the ends of texts whose characters have one byte to four bytes.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_ends(void) {
  static const struct cut_case cases[] = {
    {"an empty text", "", {0, 0}},
    {"characters of one byte", "a/bc", {4, 3, 2, 1, 0, 0}},
    {"a character of two bytes", "a\xC3\xA9" "b", {4, 3, 3, 1, 0, 0}},
    {"a character of three bytes", "a\xE2\x82\xAC" "b", {5, 4, 4, 4, 1, 0, 0}},
    {"a character of four bytes", "a\xF0\x9F\x98\x80" "b", {6, 5, 5, 5, 5, 1, 0, 0}},
    {"a last character without room", "a\xC3\xA9", {3, 3, 1, 0, 0}},
    // A text that fits is given whole, also when it begins in the middle of a character.
    {"a text that begins with a following byte", "\xA9" "b", {2, 1, 0, 0}},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_end(&cases[i]);
  }
  static const char text[] = "abc";
  const char *whole = utf8_find_end(text, SIZE_MAX);
  failure_count += unit_test_report("the end of a text without a limit", "it is the whole text", whole == text);
  const char *nothing = utf8_find_end(NULL, 3);
  return failure_count + unit_test_null("the end of no text", nothing);
}

/** {@inheritdoc} */
size_t run_cut_unit_tests(void) {
  size_t failure_count = check_starts();
  failure_count += check_byte_in_front();
  failure_count += check_ends();
  return failure_count;
}
