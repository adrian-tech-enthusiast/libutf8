# libutf8

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libutf8/actions/workflows/unit-tests.yml) |

A C library with one header for the rules of UTF-8. It writes a character, counts the characters of
a text, and cuts a text so that no character is cut in the middle. It also finds control characters,
which can move the cursor of a terminal or start a new line in a log.

## Features

- **Cut between two characters:** a letter such as `é` has two bytes, and `snprintf()` cuts between
  them when there is no more room. `utf8_measure_start()` tells how much of a text fits as whole
  characters, and `utf8_find_end()` finds the end of a long text, such as the name of the file at
  the end of a path.
- **No control characters from outside:** `utf8_replace_controls()` makes one space of each line
  break, tab and other control character. `utf8_take_clean_byte()` does the same on the way into a
  stream or an array, and the text itself stays as it is. `utf8_measure_control()` finds one. This
  is for a terminal that is set to UTF-8.
- **Any character as UTF-8:** `utf8_write_character()` writes the one to four bytes of a number of
  Unicode, and refuses a number that is no character.
- **An answer for any bytes:** each function takes a text that isn't UTF-8 too, and none reads
  behind the end of a text. A `NULL` is allowed everywhere.
- **Nothing to link:** the library is one header, and the compiler can place each function's code
  where it is called. There is no allocation, and nothing is kept between two calls. So several
  threads can use it at the same time.

**What it doesn't do:** it doesn't check whether a text is UTF-8, and it knows nothing about the
width of a character on a screen, about small and large letters, or about other encodings. And it
replaces only what Unicode counts as a control character. So these stay:

- the line separator U+2028 and the paragraph separator U+2029, which some readers of a log take as
  the end of a line;
- the characters that change the direction of a text, such as U+202E, behind which a name is shown
  backwards: U+202A to U+202E, and U+2066 to U+2069.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| [RFC 3629, UTF-8, a transformation format of ISO 10646](https://www.rfc-editor.org/rfc/rfc3629) (IETF, 2003, STD 63), section 3 | the one to four bytes of each character, and the numbers that are refused: U+D800 to U+DFFF, and above U+10FFFF | `utf8_write_character()` |
| the same section | the highest bits of a byte, which tell whether it begins a character | `utf8_measure_start()`, `utf8_find_end()`, `utf8_count_characters()` |
| the same RFC, section 6 | the byte-order mark, and its three bytes | `utf8_measure_byte_order_mark()` |

What is different: the RFC wants a program that decodes UTF-8 to refuse wrong bytes. This library
decodes nothing. It looks only at the highest bits of each byte, and gives an answer for wrong bytes
too.

## Requirements

You need a C11 compiler, such as `gcc` or `clang`, and the standard library that comes with it.

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest), and
`.github/build.sh` fetches it.

## Installation

The library is one header: each function is `static inline`, so there is no library file. The newest
version is on the [releases page](https://github.com/adrian-tech-enthusiast/libutf8/releases). This
command installs version 1.1.1:

```bash
VERSION=v1.1.1
sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libutf8/$VERSION/include/utf8.h -o /usr/local/include/utf8.h
```

## Usage

### Example 1: a long path in a message

A message has room for the last 18 bytes of the path `/home/ana/música/canción.ogg`. They begin in
the middle of the `ú`, which has the two bytes `C3 BA`, and a terminal would show a wrong character
there. The end that the library finds begins at the next character:

```c
#include <stdio.h>
#include <utf8.h>

#define MOST_BYTES 18

int main(void) {
  const char *path = "/home/ana/m\xC3\xBAsica/canci\xC3\xB3n.ogg";
  const char *end = utf8_find_end(path, MOST_BYTES);
  const char *dots = (end == path) ? "" : "...";
  printf("Error: cannot open '%s%s'.\n", dots, end);
  return 0;
}
```

It prints:

```text
Error: cannot open '...sica/canción.ogg'.
```

### Example 2: a name that holds a line break

The name of a file may hold any character but `/`. This one tries to add a line of its own to the
log of a program. With a space in the place of the line break, it stays one line:

```c
#include <stdio.h>
#include <utf8.h>

int main(void) {
  char name[] = "report.csv\n[ERROR] The disk is full.";
  utf8_replace_controls(name);
  printf("[INFO] A new file: '%s'\n", name);
  return 0;
}
```

It prints:

```text
[INFO] A new file: 'report.csv [ERROR] The disk is full.'
```

### Example 3: the same name, and nobody may change it

A name that belongs to somebody else, or to a constant, has to stay as it is. This program takes it
byte by byte on the way to the screen, without a copy:

```c
#include <stdio.h>
#include <utf8.h>

int main(void) {
  const char *rest = "report.csv\n[ERROR] The disk is full.";
  printf("[INFO] A new file: '");
  while (*rest != '\0') {
    char byte = utf8_take_clean_byte(&rest);
    putchar(byte);
  }
  printf("'\n");
  return 0;
}
```

It prints:

```text
[INFO] A new file: 'report.csv [ERROR] The disk is full.'
```

### Example 4: a text that was cut before

A file has 8 bytes for the name of each town. `San José` has 9, so whoever wrote the file cut it in
the middle of the `é`, and the last byte is no character any more. This program leaves it away:

```c
#include <stdio.h>
#include <utf8.h>

int main(void) {
  const char field[8] = {'S', 'a', 'n', ' ', 'J', 'o', 's', '\xC3'};
  size_t length = utf8_measure_start(field, sizeof(field));
  printf("%.*s (%zu bytes)\n", (int)length, field, length);
  return 0;
}
```

It prints:

```text
San Jos (7 bytes)
```

The field has no closing zero byte, and needs none: the size says where it ends. A text that
`snprintf()` has cut is the same case. There the size is one less than that of the array.

### Compiling

Save an example as `my_program.c`, and compile it:

```bash
gcc -o my_program my_program.c
```

## API

Each function is described in [`include/utf8.h`](include/utf8.h):

| Function | What it does |
|---|---|
| `size_t utf8_write_character(uint32_t character, char *bytes_out)` | writes a character as UTF-8, and gives the number of its bytes: 1 to 4, and 0 for a number that is no character |
| `size_t utf8_measure_start(const char *text, size_t most_bytes)` | tells how many bytes of the start of a text fit without a character that is cut |
| `const char* utf8_find_end(const char *text, size_t most_bytes)` | finds the end of a text that has no more bytes than asked for, and begins with a whole character |
| `size_t utf8_count_characters(const char *text)` | counts the characters of a text |
| `size_t utf8_measure_control(const char *text)` | tells how many bytes the control character at the start of a text has: 1, 2, or 0 when there is none |
| `void utf8_replace_controls(char *text)` | makes one space of each control character |
| `char utf8_take_clean_byte(const char **rest)` | gives the next byte of a text, with a space for a control character, and goes behind it. At the end it gives the zero byte, and stays there |
| `size_t utf8_measure_byte_order_mark(const char *text, size_t most_bytes)` | tells how many bytes the byte-order mark at the start of a text has: 3, or 0 when there is none |
| `UTF8_CHARACTER_SIZE` | no function, but a number: the most bytes of a character, 4 |

**What a caller has to know:**

- **`most_bytes` counts bytes**, and doesn't count a closing zero byte. For an array of 100 bytes
  that gets a text with its closing zero byte, it is 99.
- **The size of a text doesn't have to be known.** Every function ends at the closing zero byte.
  `utf8_measure_start()` and `utf8_measure_byte_order_mark()` also take a text without one, when
  `most_bytes` isn't more than the text has.
- **A long text goes into a stream faster in pieces.** In a program with threads, each `fputc()`
  waits for the lock of the stream. So let `utf8_take_clean_byte()` fill an array of some hundred
  bytes, and give the array to `fwrite()`.
- **A terminal that isn't set to UTF-8 isn't safe from a text in UTF-8.** It takes each byte from
  80 to 9F as a control character, also in the middle of a letter. `Û` has the bytes `C3 9B`, and
  `9B` begins a command there. Nobody can take such bytes away without losing letters. So the
  library leaves them, in a letter and alone. A terminal that is set to UTF-8 takes neither as a
  command.
- **Join texts before you clean them.** The byte `C2` at the end of one text and `85` at the start
  of the next are no control character, and together they are U+0085.
- **A character isn't always what a reader sees as one letter.** An accent can be a character of its
  own behind its letter. The library can cut between the two.

## How it is built

All of it is in `utf8.h`. Each public function stands alone, but for two: `utf8_take_clean_byte()`
asks `utf8_measure_control()` at each place of the text, and `utf8_replace_controls()` writes what
it gives. Three short parts are shared, and their names begin with `utf8_internal_`:

- **`utf8_internal_is_following()`** tells whether a byte follows the first one of a character. A
  text is cut and counted with this question alone.
- **`utf8_internal_following_count()`** reads from the first byte how many have to follow.
  `utf8_measure_start()` goes back to the last first byte, and compares this number with the bytes
  that are there.
- **`utf8_internal_following_byte()`** makes one of the bytes that follow, for
  `utf8_write_character()`.

The constants stand at the top of the header, each with its meaning.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and
   runs the tests.
3. Open a pull request that says what you changed and why.

What you send in comes under Apache-2.0 too, as section 5 of the license says.

## License

[Apache License 2.0](LICENSE). You may use, change and pass on the library, also in a program that
is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have to stay with it, and a
file that you change has to say so.

To credit the library, name it with its author and its address:

> libutf8 by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/libutf8

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
