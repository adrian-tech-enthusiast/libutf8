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
 * @file utf8.h
 * @brief Write a character as UTF-8, cut a text between two characters, count them, and find
 *   control characters and a byte-order mark.
 *
 * RFC 3629 describes UTF-8: its section 3 has the one to four bytes of each character, and its
 * section 6 the byte-order mark. The highest bits of a byte are its mark. They tell whether a
 * character begins there, and how many bytes follow, or whether the byte follows another one.
 *
 * The functions that read a text look at these marks alone. They don't check that the text is
 * UTF-8, and give an answer for any bytes.
 *
 * No function keeps anything between two calls, so several threads can use them at the same time.
 */

#ifndef UTF8_H
#define UTF8_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/**
 * The most bytes that a character has: the size of an array for one.
 */
#define UTF8_CHARACTER_SIZE 4

/**
 * The characters from which UTF-8 needs two bytes, three and four.
 */
#define UTF8_INTERNAL_FIRST_WITH_TWO_BYTES 0x80
#define UTF8_INTERNAL_FIRST_WITH_THREE_BYTES 0x800
#define UTF8_INTERNAL_FIRST_WITH_FOUR_BYTES 0x10000

/**
 * The numbers that are no characters: the halves of a surrogate pair, from the first one to the
 * last one, and everything above the last character.
 */
#define UTF8_INTERNAL_FIRST_SURROGATE 0xD800
#define UTF8_INTERNAL_LAST_SURROGATE 0xDFFF
#define UTF8_INTERNAL_LAST_CHARACTER 0x10FFFF

/**
 * The marks of the first byte, when one byte follows it, two and three. A character of one byte
 * has no mark. Each mark is larger than the one before it.
 */
#define UTF8_INTERNAL_MARK_OF_TWO_BYTES 0xC0
#define UTF8_INTERNAL_MARK_OF_THREE_BYTES 0xE0
#define UTF8_INTERNAL_MARK_OF_FOUR_BYTES 0xF0

/**
 * The mark of each byte that follows the first one, and the bits of a byte where it stands.
 */
#define UTF8_INTERNAL_FOLLOWING_MARK 0x80
#define UTF8_INTERNAL_MARK_BITS 0xC0

/**
 * The bits of the character in a byte that follows the first one, and how many they are.
 */
#define UTF8_INTERNAL_VALUE_BITS 0x3F
#define UTF8_INTERNAL_VALUE_BIT_COUNT 6

/**
 * The control characters with one byte: the ones below the space, and the one that deletes.
 */
#define UTF8_INTERNAL_SPACE 0x20
#define UTF8_INTERNAL_DELETE 0x7F

/**
 * The control characters with two bytes, U+0080 to U+009F: their first byte, which is the same for
 * all of them, and the largest second one. The smallest is UTF8_INTERNAL_FOLLOWING_MARK.
 */
#define UTF8_INTERNAL_CONTROL_FIRST_BYTE 0xC2
#define UTF8_INTERNAL_CONTROL_LAST_SECOND_BYTE 0x9F

/**
 * The byte-order mark, U+FEFF, and the number of its bytes.
 */
#define UTF8_INTERNAL_BYTE_ORDER_MARK "\xEF\xBB\xBF"
#define UTF8_INTERNAL_BYTE_ORDER_MARK_LENGTH 3

/**
 * Give one of the bytes that follow the first one of a character.
 *
 * @param uint32_t character
 *   The number of the character in Unicode.
 * @param size_t later_count
 *   How many bytes follow this one: each holds 6 bits of the character, the last one the lowest.
 *
 * @return char
 *   The byte.
 */
static inline char utf8_internal_following_byte(uint32_t character, size_t later_count) {
  uint32_t bits = character >> (later_count * UTF8_INTERNAL_VALUE_BIT_COUNT);
  return (char)(UTF8_INTERNAL_FOLLOWING_MARK | (bits & UTF8_INTERNAL_VALUE_BITS));
}

/**
 * Tell whether a byte has the mark of the ones that follow the first byte of a character.
 *
 * @param char byte
 *   The byte.
 *
 * @return bool
 *   true when it has. false for a first byte, a character of one byte, and the closing zero byte.
 */
static inline bool utf8_internal_is_following(char byte) {
  return ((unsigned char)byte & UTF8_INTERNAL_MARK_BITS) == UTF8_INTERNAL_FOLLOWING_MARK;
}

/**
 * Read from the first byte of a character how many bytes have to follow it.
 *
 * @param char first_byte
 *   The first byte.
 *
 * @return size_t
 *   The number of bytes, from 0 to 3.
 */
static inline size_t utf8_internal_following_count(char first_byte) {
  unsigned char byte = (unsigned char)first_byte;
  if (byte < UTF8_INTERNAL_MARK_OF_TWO_BYTES) {
    return 0;
  }
  if (byte < UTF8_INTERNAL_MARK_OF_THREE_BYTES) {
    return 1;
  }
  return (byte < UTF8_INTERNAL_MARK_OF_FOUR_BYTES) ? 2 : 3;
}

/**
 * Write a character as UTF-8.
 *
 * It writes no closing zero byte, so a caller can put characters one after the other.
 *
 * @param uint32_t character
 *   The number of the character in Unicode. 0 is a character too: it is one zero byte, and a text
 *   ends there.
 * @param char *bytes_out
 *   Receives the bytes of the character, on success only. It needs room for as many as the
 *   character has; UTF8_CHARACTER_SIZE is enough for each.
 *
 * @return size_t
 *   The number of bytes written, 1 to 4. 0 when bytes_out is NULL, or the number is no character:
 *   half of a surrogate pair, 0xD800 to 0xDFFF, or above 0x10FFFF.
 */
static inline size_t utf8_write_character(uint32_t character, char *bytes_out) {
  bool is_surrogate = (character >= UTF8_INTERNAL_FIRST_SURROGATE && character <= UTF8_INTERNAL_LAST_SURROGATE);
  if (bytes_out == NULL || is_surrogate || character > UTF8_INTERNAL_LAST_CHARACTER) {
    return 0;
  }
  if (character < UTF8_INTERNAL_FIRST_WITH_TWO_BYTES) {
    bytes_out[0] = (char)character;
    return 1;
  }
  if (character < UTF8_INTERNAL_FIRST_WITH_THREE_BYTES) {
    bytes_out[0] = (char)(UTF8_INTERNAL_MARK_OF_TWO_BYTES | (character >> UTF8_INTERNAL_VALUE_BIT_COUNT));
    bytes_out[1] = utf8_internal_following_byte(character, 0);
    return 2;
  }
  if (character < UTF8_INTERNAL_FIRST_WITH_FOUR_BYTES) {
    bytes_out[0] = (char)(UTF8_INTERNAL_MARK_OF_THREE_BYTES | (character >> (2 * UTF8_INTERNAL_VALUE_BIT_COUNT)));
    bytes_out[1] = utf8_internal_following_byte(character, 1);
    bytes_out[2] = utf8_internal_following_byte(character, 0);
    return 3;
  }
  bytes_out[0] = (char)(UTF8_INTERNAL_MARK_OF_FOUR_BYTES | (character >> (3 * UTF8_INTERNAL_VALUE_BIT_COUNT)));
  bytes_out[1] = utf8_internal_following_byte(character, 2);
  bytes_out[2] = utf8_internal_following_byte(character, 1);
  bytes_out[3] = utf8_internal_following_byte(character, 0);
  return UTF8_CHARACTER_SIZE;
}

/**
 * Measure a text, or the part of it that may be read.
 *
 * @param const char *text
 *   The text. It needs no closing zero byte when it has as many bytes as most_bytes says.
 * @param size_t most_bytes
 *   The most bytes to read. SIZE_MAX stands for all of them.
 *
 * @return size_t
 *   The bytes before the closing zero byte, at most most_bytes.
 */
static inline size_t utf8_internal_length(const char *text, size_t most_bytes) {
  // No text is longer than PTRDIFF_MAX, so a larger number stands for all of it. gcc warns when
  // memchr() gets such a number.
  if (most_bytes > PTRDIFF_MAX) {
    return strlen(text);
  }

  // memchr() stops at the first zero byte, and reads nothing behind it.
  const char *closing_zero = memchr(text, '\0', most_bytes);
  return (closing_zero != NULL) ? (size_t)(closing_zero - text) : most_bytes;
}

/**
 * Measure how much of a text fits without a character that is cut: for a message with little room,
 * for example, or behind snprintf(), which cuts between any two bytes.
 *
 * When the last character lost a part of its bytes, what is left of it isn't counted.
 *
 * @param const char *text
 *   The text. It needs no closing zero byte when it has as many bytes as most_bytes says.
 * @param size_t most_bytes
 *   The most bytes that the start of the text may have. SIZE_MAX stands for all of them.
 *
 * @return size_t
 *   The number of bytes of the start. 0 when text is NULL, or not even the first character fits.
 */
static inline size_t utf8_measure_start(const char *text, size_t most_bytes) {
  if (text == NULL) {
    return 0;
  }

  size_t length = utf8_internal_length(text, most_bytes);

  // Back to the first byte of the last character: it stands right before this place.
  size_t place = length;
  while (place > 0 && utf8_internal_is_following(text[place - 1])) {
    place--;
  }
  if (place == 0) {
    // There is no first byte, so no character was cut at the end.
    return length;
  }
  size_t following_count = utf8_internal_following_count(text[place - 1]);
  return (length - place < following_count) ? place - 1 : length;
}

/**
 * Find the end of a text that has no more bytes than asked for: of a long path in a message, for
 * example, the part with the name of the file.
 *
 * A text that fits is given whole. The end of a longer one never starts in the middle of a
 * character, but at the next one.
 *
 * @param const char *text
 *   The text, with its closing zero byte.
 * @param size_t most_bytes
 *   The most bytes that the end may have, without the closing zero byte.
 *
 * @return const char*
 *   A place in the text itself: its start when the whole text fits. NULL when text is NULL.
 */
static inline const char* utf8_find_end(const char *text, size_t most_bytes) {
  if (text == NULL) {
    return NULL;
  }
  size_t length = strlen(text);
  if (length <= most_bytes) {
    return text;
  }
  const char *end = &text[length - most_bytes];

  // The search ends at the closing zero byte at the latest.
  while (utf8_internal_is_following(*end)) {
    end++;
  }
  return end;
}

/**
 * Count the characters of a text: the bytes that begin one.
 *
 * It isn't always the width on a screen. A character can be two columns wide there, and an accent
 * that is a character of its own has no width.
 *
 * @param const char *text
 *   The text, with its closing zero byte.
 *
 * @return size_t
 *   The number of characters; 0 when text is NULL.
 */
static inline size_t utf8_count_characters(const char *text) {
  if (text == NULL) {
    return 0;
  }
  size_t count = 0;
  for (const char *place = text; *place != '\0'; place++) {
    if (!utf8_internal_is_following(*place)) {
      count++;
    }
  }
  return count;
}

/**
 * Measure the control character at the start of a text. In a terminal, such a character can move
 * the cursor or hide a line, so a text from outside shouldn't bring one along.
 *
 * These are U+0001 to U+001F and U+007F with one byte, and U+0080 to U+009F with two bytes. A tab
 * and a line end are among them.
 *
 * A byte from 80 to 9F alone is none. It can stand in the middle of a letter, as in C3 9B, and only
 * a terminal that isn't set to UTF-8 takes it as a control character. A longer form of a control
 * character, such as C0 8A for a line end, is none either: RFC 3629 forbids every reader to take
 * it.
 *
 * @param const char *text
 *   The text, with its closing zero byte.
 *
 * @return size_t
 *   The number of its bytes, 1 or 2. 0 when the text begins with another character, is empty, or is
 *   NULL.
 */
static inline size_t utf8_measure_control(const char *text) {
  if (text == NULL || text[0] == '\0') {
    return 0;
  }
  unsigned char first = (unsigned char)text[0];
  if (first < UTF8_INTERNAL_SPACE || first == UTF8_INTERNAL_DELETE) {
    return 1;
  }
  if (first != UTF8_INTERNAL_CONTROL_FIRST_BYTE) {
    return 0;
  }

  // The second byte is there: it is the closing zero byte at the latest.
  unsigned char second = (unsigned char)text[1];
  return (second >= UTF8_INTERNAL_FOLLOWING_MARK && second <= UTF8_INTERNAL_CONTROL_LAST_SECOND_BYTE) ? 2 : 0;
}

/**
 * Give the next byte of a text without its control characters, and go behind what was read: a space
 * for each control character, whether it has one byte or two, and every other byte as it is. So a
 * text goes into a stream or into an array, and stays as it is itself:
 *
 *    const char *rest = text;
 *    while (*rest != '\0') {
 *      char byte = utf8_take_clean_byte(&rest);
 *      fputc(byte, stream);
 *    }
 *
 * The control characters are those of utf8_measure_control(): a line break and a tab are among
 * them. The first of their two bytes alone, as at the end of a text that was cut, is none.
 *
 * @param const char **rest
 *   The address of the place that is read next. It stands behind the byte or the control character
 *   afterwards. At the closing zero byte it stays there, so a loop that counts bytes has to end
 *   there too.
 *
 * @return char
 *   The byte. The zero byte at the end of the text, and when rest or the place is NULL.
 */
static inline char utf8_take_clean_byte(const char **rest) {
  if (rest == NULL || *rest == NULL) {
    return '\0';
  }
  const char *text = *rest;
  if (text[0] == '\0') {
    return '\0';
  }
  size_t control_length = utf8_measure_control(text);
  *rest += (control_length > 0) ? control_length : 1;
  return (control_length > 0) ? ' ' : text[0];
}

/**
 * Replace each control character of a text with one space, in the text itself. The control
 * characters are those of utf8_measure_control(): a line break and a tab are among them.
 *
 * One with two bytes becomes one space too, so the text can get shorter. A text that has to stay as
 * it is goes through utf8_take_clean_byte() instead.
 *
 * Two texts that are joined later can make a new control character: C2 at the end of the first one
 * and 85 at the start of the second. So they are joined first, and cleaned then.
 *
 * @param char *text
 *   The text, with its closing zero byte. NULL does nothing.
 */
static inline void utf8_replace_controls(char *text) {
  if (text == NULL) {
    return;
  }
  const char *rest = text;
  char *end = text;
  while (*rest != '\0') {
    *end = utf8_take_clean_byte(&rest);
    end++;
  }
  *end = '\0';
}

/**
 * Measure the byte-order mark at the start of a text. Some editors write this mark, U+FEFF, in
 * front of a file in UTF-8. It is no part of what the file says.
 *
 * @param const char *text
 *   The text. It needs no closing zero byte when it has as many bytes as most_bytes says.
 * @param size_t most_bytes
 *   The most bytes to look at. SIZE_MAX stands for all of them.
 *
 * @return size_t
 *   3 when the text begins with the mark; otherwise 0, also when text is NULL.
 */
static inline size_t utf8_measure_byte_order_mark(const char *text, size_t most_bytes) {
  if (text == NULL || most_bytes < UTF8_INTERNAL_BYTE_ORDER_MARK_LENGTH) {
    return 0;
  }

  // The comparison ends at the closing zero byte of a shorter text.
  int difference = strncmp(text, UTF8_INTERNAL_BYTE_ORDER_MARK, UTF8_INTERNAL_BYTE_ORDER_MARK_LENGTH);
  return (difference == 0) ? UTF8_INTERNAL_BYTE_ORDER_MARK_LENGTH : 0;
}

#endif // UTF8_H
