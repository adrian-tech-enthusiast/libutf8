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
 * @file control_unit_tests.c
 * @brief The tests of control characters.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include "../include/utf8.h"
#include "control_unit_tests.h"

/**
 * The last character with two bytes.
 */
#define LAST_WITH_TWO_BYTES 0x7FF

/**
 * Room for the longest text whose control characters are replaced.
 */
#define TEXT_SIZE 16

/**
 * Tell from the number of a character in Unicode how many bytes it has as a control character.
 *
 * @param uint32_t character
 *   The character.
 *
 * @return size_t
 *   The number of bytes; 0 when it is no control character.
 */
static size_t find_control_length(uint32_t character) {
  if (character >= 0x80 && character <= 0x9F) {
    return 2;
  }
  bool is_short_control = (character >= 0x01 && character <= 0x1F) || character == 0x7F;
  return is_short_control ? 1 : 0;
}

/**
 * Check every character with one byte and with two.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_each_character(void) {
  size_t wrong_count = 0;
  for (uint32_t character = 0; character <= LAST_WITH_TWO_BYTES; character++) {
    char text[] = "####";
    (void)utf8_write_character(character, text);
    size_t length = utf8_measure_control(text);
    size_t expected_length = find_control_length(character);
    if (length != expected_length) {
      printf("  U+%04X gives %zu instead of %zu.\n", (unsigned int)character, length, expected_length);
      wrong_count++;
    }
  }
  return unit_test_size("the characters with one byte or two whose answer is wrong", wrong_count, 0);
}

/**
 * A text that begins with no control character.
 */
struct start_case {

  /**
   * What the text begins with.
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
};

/**
 * Check texts that begin with no control character.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_missing_controls(void) {
  static const struct start_case cases[] = {
    {"no text", NULL},
    {"an empty text", ""},
    {"a control character behind a letter", "a\n"},
    {"the first of two bytes alone", "\xC2"},
    {"the second of two bytes alone", "\x85"},
    {"the character behind the last control character", "\xC2\xA0"},
    {"a character of three bytes", "\xE2\x82\xAC"},
  };
  size_t failure_count = 0;
  unit_test_begin_case("utf8_measure_control()");
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    size_t length = utf8_measure_control(cases[i].text);
    failure_count += unit_test_size(cases[i].name, length, 0);
  }
  unit_test_end_case();
  return failure_count;
}

/**
 * A text, and the same one without its control characters.
 */
struct replaced_case {

  /**
   * What the text holds.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text.
   *
   * @var char text[TEXT_SIZE].
   */
  char text[TEXT_SIZE];

  /**
   * What is left of it.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Texts with control characters and without, for the function that changes a text and for the one
 * that leaves it as it is. Where two bytes become one, what follows moves.
 */
static const struct replaced_case control_cases[] = {
  {"an empty text", "", ""},
  {"a text without a control character", "a b\xC3\xA9", "a b\xC3\xA9"},
  {"a line break and a tab", "a\r\nb\tc", "a  b c"},
  {"the first and the last one with one byte", "\x01\x1F\x7F", "   "},
  {"the first and the last one with two bytes", "a\xC2\x80" "b\xC2\x9F" "c", "a b c"},
  {"the first of two bytes alone at the end", "a\xC2", "a\xC2"},
  {"a letter whose second byte is 9B", "\xC3\x9B" "2J", "\xC3\x9B" "2J"},
  {"a letter whose second and third byte are from 80 to 9F", "\xE1\x80\x80", "\xE1\x80\x80"},
  {"the byte 9B alone", "a\x9B" "2J", "a\x9B" "2J"},
  {"a line end in a longer form", "a\xC0\x8A" "b", "a\xC0\x8A" "b"},
  {"the separator of two lines, and a change of the direction", "\xE2\x80\xA8\xE2\x80\xAE", "\xE2\x80\xA8\xE2\x80\xAE"},
};

/**
 * Check what is left of each text.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_replaced_controls(void) {
  size_t failure_count = 0;
  unit_test_begin_case("utf8_replace_controls()");
  for (size_t i = 0; i < sizeof(control_cases) / sizeof(control_cases[0]); i++) {
    struct replaced_case test = control_cases[i];
    utf8_replace_controls(test.text);
    failure_count += unit_test_text(test.name, test.text, test.expected);
  }
  unit_test_end_case();

  // It does nothing. A write would end the program here.
  utf8_replace_controls(NULL);
  return failure_count;
}

/**
 * Take every byte of a text, and one more, which has to be the zero byte again.
 *
 * @param const struct replaced_case *test
 *   The text, and what has to come.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_taken_text(const struct replaced_case *test) {
  const struct replaced_case before = *test;
  char taken[TEXT_SIZE] = "";
  const char *rest = test->text;
  size_t count = 0;
  while (*rest != '\0' && count < TEXT_SIZE - 1) {
    taken[count] = utf8_take_clean_byte(&rest);
    count++;
  }
  size_t failure_count = unit_test_text(test->name, taken, test->expected);
  char last_byte = utf8_take_clean_byte(&rest);
  size_t text_length = strlen(test->text);
  bool stays_at_end = (last_byte == '\0' && rest == &test->text[text_length]);
  failure_count += unit_test_report("it gives the zero byte and stays at the end of", test->name, stays_at_end);
  int difference = memcmp(before.text, test->text, TEXT_SIZE);
  failure_count += unit_test_report("it changes nothing of", test->name, difference == 0);
  return failure_count;
}

/**
 * Check that a control character of two bytes is left behind in one step, and a cut one isn't
 * looked for behind the end of the text.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_single_steps(void) {
  // The second byte of a control character stands right behind the end of the first text.
  static const char cut_text[] = "\xC2\0\x85";
  const char *rest = cut_text;
  char byte = utf8_take_clean_byte(&rest);
  size_t failure_count = unit_test_report("the first of two bytes at the end", "comes as it is, and the text ends there", byte == '\xC2' && rest == &cut_text[1]);

  const char whole_text[] = "\xC2\x85" "a";
  rest = whole_text;
  byte = utf8_take_clean_byte(&rest);
  failure_count += unit_test_report("a control character of two bytes", "is one space, and one step", byte == ' ' && rest == &whole_text[2]);

  byte = utf8_take_clean_byte(NULL);
  failure_count += unit_test_report("no place to read", "gives the zero byte", byte == '\0');
  rest = NULL;
  byte = utf8_take_clean_byte(&rest);
  failure_count += unit_test_report("no text", "gives the zero byte, and stays NULL", byte == '\0' && rest == NULL);
  return failure_count;
}

/**
 * Check that the bytes that are taken are those that utf8_replace_controls() leaves, and that the
 * text itself stays as it is.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_taken_bytes(void) {
  size_t failure_count = 0;
  unit_test_begin_case("utf8_take_clean_byte()");
  for (size_t i = 0; i < sizeof(control_cases) / sizeof(control_cases[0]); i++) {
    failure_count += check_taken_text(&control_cases[i]);
  }
  failure_count += check_single_steps();
  unit_test_end_case();
  return failure_count;
}

/** {@inheritdoc} */
size_t run_control_unit_tests(void) {
  size_t failure_count = check_each_character();
  failure_count += check_missing_controls();
  failure_count += check_replaced_controls();
  failure_count += check_taken_bytes();
  return failure_count;
}
