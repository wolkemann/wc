# cworld

My C learning playground.

| Folder | What it is |
| --- | --- |
| `wstring/` | String helpers: `strtrim`, `strend` |
| `wfile/` | Reads a whole file into memory |
| `whexdump/` | Hexdump library and command line tool |
| `wpng/` | PNG decoder (uses zlib only for decompression) |
| `main.c` | SDL3 window that shows a decoded PNG |

## Building

From an MSYS2 UCRT64 shell, with `gcc`, `make`, `zlib` and `SDL3` installed:

```sh
./build.sh            # builds and runs the PNG viewer
make -C whexdump      # same for wfile and wpng
```

---

# Homework

Work from top to bottom: the levels get harder. For each exercise:

1. Reproduce the problem **before** touching the code.
2. Try to fix it without opening the hint.
3. Check the "Done when" line, then make one commit per exercise.

## Level 0: let the compiler help

### [ ] 0.1 Turn on more warnings

`build.sh` compiles with no warning flags at all. Add `-Wall -Wextra -Wshadow -Wmissing-prototypes`
there and to the three Makefiles, then read every warning. Several of them point at exercises below.

**Learn:** what each flag checks, and why a warning is often a bug.
**Done when:** you can explain every warning. They should disappear as you do the exercises.

### [ ] 0.2 Write a test program

Create `tests/test_wstring.c` with a `main` that uses `assert` from `<assert.h>` to check `strtrim` and
`strend`. Include the boring cases: empty string, only spaces, nothing to trim, suffix longer than the string.

**Learn:** testing edge cases. You will reuse this in every level.
**Done when:** one command builds and runs the tests. Some should fail for now: see 1.1.

## Level 1: memory bugs

### [ ] 1.1 `strtrim` writes before the start of the string

Call it with `TRIM_END` on `""` and on `"   "`. In `wstring/wstring.c`, where does `str_endptr` point when
the string is empty? What stops the `while` loop when every character is a space?

It matters even when nothing crashes: the function silently overwrites memory that belongs to something else.

**Learn:** pointer bounds, undefined behaviour.
**Done when:** your tests pass, including one where the string sits in the middle of a larger array and the
bytes before it are unchanged.

<details><summary>Hint</summary>

The loop needs a second condition comparing two pointers. It is easier if `str_endptr` points one *past* the
last character and you look at the character before it.

</details>

### [ ] 1.2 `whexdump` overflows its buffer

```sh
cd whexdump && make
head -c 31 /dev/zero > z31.bin
./whexdump.exe z31.bin
```

This crashes, or prints nothing. A 32 byte file is fine. With the default layout it goes wrong whenever
`size % 32` is between 26 and 31, so most files hide the bug.

On paper, count exactly how many characters one full line needs: hex digits, spaces, block separators, the
tab, the `|` characters, the text and the newline. Compare that with the `buf_size` formula. What is
`remaining` doing there?

**Learn:** sizing buffers, off-by-a-few errors, why "it works on my file" proves little.
**Done when:** a loop testing every size from 0 to 200, with a few different block settings, never writes
past the buffer.

<details><summary>Hint</summary>

A line costs 3 characters per byte in the hex part and 1 per byte in the text part, plus one extra per block
in **each** part, plus a few fixed characters. To detect overflows, compare `o_buffer - start_buffer` with
`buf_size` in an `assert` before printing.

</details>

### [ ] 1.3 The viewer crashes when the image is missing

Rename `portrait.png` and run `main.exe`. `decode_png` correctly returns `NULL`, but `SDL_AppInit` uses
the result anyway.

While you are in that function:

- There are two variables called `surface`. Which one does `if(surface == NULL)` check?
- What happens after `SDL_CreateTextureFromSurface` fails?

**Learn:** checking return values, variable shadowing.
**Done when:** a missing file gives a clear message and a clean exit, and there is one `surface`.

### [ ] 1.4 Free what you allocate

`png` and `texture` are never released. Do it in `SDL_AppQuit`. Remember that it also runs when
`SDL_AppInit` fails halfway.

**Learn:** ownership: for every allocation, who frees it and when?
**Done when:** you can point to the matching release for every resource the program creates.

## Level 2: better functions

### [ ] 2.1 Clean up the headers

- `whexdump.h` and `wstring.h` use the same include guard, `W_STRING_H`. Include both in one file and call a
  function from each. What happens, and why?
- `whexdump.h` and `wfile.h` use `size_t` without including the header that defines it.
- `whexdump.c` does not include its own header. What mistake would the compiler catch if it did?

**Learn:** how `#include` and guards work, self-contained headers.
**Done when:** a `.c` file containing only `#include "whexdump.h"` compiles, and likewise for each header.

### [ ] 2.2 Use `const` correctly

Which parameters of `whexdump`, `strend` and `strtrim` are only read? Mark those pointers `const`.

**Learn:** `const char *` against `char *const`, and `const` as documentation the compiler enforces.

### [ ] 2.3 Make the `strtrim` comment true

The comment says it trims leading newlines, but only spaces are removed on the left. Decide what it should do,
then make the code, the comment and the tests agree. Look at `isspace`, and find out why its argument should be
cast to `unsigned char`.

### [ ] 2.4 Libraries should not call `exit`

`wread_file`, `whexdump`, and in `wpng.c` `get_channels` and `concat_IDAT`, kill the whole program on error.
A caller cannot recover or clean up. Make them report failure instead, and update every caller.

**Learn:** error handling in C, and the `goto cleanup` pattern you already use in `decode_png_from_memory`.
**Done when:** `exit` appears only in files that have a `main`, errors go to `stderr`, and nothing leaks on
the failure paths.

### [ ] 2.5 Make `wread_file` trustworthy, then reuse it

It ignores the results of `fseek`, `ftell` and `fread`. What does `ftell` return on failure, and what does
that become when stored in a `size_t`?

The same "read a whole file" code exists three times: in `wfile.c`, `whexdump/main.c` and `decode_png`.
Once yours is solid, use it in `whexdump/main.c`.

**Learn:** signed to unsigned conversion, short reads, removing duplication.

### [ ] 2.6 Give `whexdump` real options

Support `whexdump [-b bytes_per_block] [-n blocks_per_line] file`. Print a usage message when the arguments
are wrong, and return `EXIT_FAILURE` instead of `-1`.

**Learn:** `argv`, and `strtoul` (why is it better than `atoi`?).
**Done when:** `-b abc`, `-b 0`, `-b` with no value and a missing file all give a helpful message.

## Level 3: the PNG decoder

A decoder reads files made by strangers, so treat every number in the file as a possible lie.

### [ ] 3.1 Wrong colours in the viewer

`main.c` defines `SDL_BYTEORDER` as `SDL_BIG_ENDIAN`. Your CPU is little-endian. PNG stores its *integers* as
big-endian, but pixels are just bytes in R, G, B, A order.

Print the four bytes of one pixel, then read the same pixel with `SDL_ReadSurfacePixel`. Remove the define
and compare again.

**Learn:** endianness, and when it matters (multi-byte integers) or does not (byte arrays).
**Done when:** you can explain in a comment or commit message why `RGBA32` already does the right thing.

### [ ] 3.2 Validate the header

`create_IHDR_obj` copies the values without checking them. Read the
[IHDR section of the spec](https://www.w3.org/TR/png-3/#11IHDR) and reject zero sizes, unknown color types,
bit depths not allowed for the color type, and unknown compression, filter and interlace methods.

**Learn:** turning a specification into code.
**Done when:** editing those bytes in a copy of `b.png` gives a clear error. Your own hexdump helps to find them.

### [ ] 3.3 Integer overflow

In `get_scanline_stride`, all the maths is `uint32_t`. Calculate by hand the result for a width of 536870912
(2^29), 1 channel and 8 bits. A crafted file with that width makes `print_pixel` crash.

In `unfilter_bytes`, `expected_size` is a `uLongf`, which is only **32 bits** on Windows. What is
65536 * 65537 in 32 bits? The buffer ends up tiny while the loop still visits every row.

**Learn:** integer overflow, one of the classic causes of security bugs in C.
**Done when:** both cases are rejected before any `malloc`.

<details><summary>Hint</summary>

Do the maths in `uint64_t`, then compare with a limit before converting to a smaller type. To check a
multiplication without overflowing: `a > MAX / b`.

</details>

### [ ] 3.4 Check the CRC and the end of the file

Every chunk ends with a CRC that you store but never verify, and a file without `IEND` is accepted.
zlib already has a `crc32` function. Which bytes of the chunk does the CRC cover?

**Done when:** changing one byte anywhere in a copy of `portrait.png` makes decoding fail, and so does
cutting off its last 12 bytes.

### [ ] 3.5 Show `b.png` in the viewer

First let `main.c` take the file name from `argv`. Then open `b.png`: SDL answers `Parameter 'pitch' is invalid`.
Its pixels are *indexes* into a palette stored in the `PLTE` chunk, not colours.

Write a function that converts an indexed image to RGB, with 8 bit indexes only. What should happen when an index
is larger than the palette?

**Learn:** lookup tables, converting between data layouts.
**Done when:** both images show correctly, and unsupported formats give an error instead of garbage.

### [ ] 3.6 Fix `print_pixel` for small bit depths

With a bit depth of 1, 2 or 4, several pixels share one byte, but `print_pixel` assumes at least one byte
per pixel.

**Learn:** shifts and masks.
**Done when:** in a 1 bit row starting with the byte `0xA0`, the first four pixels print as 1, 0, 1, 0.

<details><summary>Hint</summary>

Find the byte with `x * depth / 8`, then shift and mask. The leftmost pixel is in the **highest** bits.

</details>

## Level 4: bigger projects

Pick whichever sounds fun.

- [ ] **One Makefile for everything.** Build all libraries, the viewer and the tests from the root, so you can
  delete the `build.sh` scripts. Also, `.gitignore` ignores `*.sh`: which script is missing from git because of it?
- [ ] **All color types.** Grayscale, gray with alpha, and 16 bit channels, all converted to RGBA.
- [ ] **Adam7 interlacing.** The decoder currently refuses these files.
- [ ] **A PNG writer.** Save raw pixels as a valid PNG, using filter 0 and zlib's `compress`.
- [ ] **Your own inflate.** Replace zlib's `uncompress`, starting from
  [RFC 1951](https://www.rfc-editor.org/rfc/rfc1951). Hard, and a great way to learn Huffman coding.

## What is already good

Keep doing these:

- `parse_png` checks that each chunk fits in the remaining data before copying it.
- `realloc` goes into a temporary pointer, so the old one is not lost on failure.
- `decode_png_from_memory` has a single cleanup path.
- Internal functions in `wpng.c` are `static`, and public ones are documented in the header.
