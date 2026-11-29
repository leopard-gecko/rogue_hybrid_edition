/* Shared UTF-8 text handling for option input and terminal cell widths.
 * Copyright (c) 2026 leopardgecko. See LICENSE.TXT.
 * This module does not depend on curses, OS APIs or the current locale.
 */
#ifndef JROGUE_UNICODE_TEXT_H
#define JROGUE_UNICODE_TEXT_H

#include <stddef.h>

/* Positions are UTF-8 byte offsets.  The returned positions are complete
 * extended-character boundaries; invalid UTF-8 bytes stand alone. */
size_t jrogue_text_next(const char *text, size_t pos);
size_t jrogue_text_prev(const char *text, size_t pos);

/* Largest complete grapheme prefix within max_bytes bytes. */
size_t jrogue_text_prefix(const char *text, size_t max_bytes);

/* Terminal columns, not code points or UTF-8 bytes. */
int jrogue_text_width(const char *text);
int jrogue_text_width_n(const char *text, size_t max_bytes);

/* Longest complete-grapheme prefix fitting within max_cells columns. */
size_t jrogue_text_prefix_cells(const char *text, int max_cells);

/* Append before + a possibly shortened label + after.  Fixed text is
 * reserved first; only label is shortened, at grapheme boundaries. */
void jrogue_text_append_labeled(char *dst, size_t dst_size, int max_cells,
                                const char *before, const char *label,
                                const char *after);

/* Encode one Unicode scalar as UTF-8 (no NUL terminator is written).
 * Return 0 for surrogates and values outside the Unicode range.
 * The destination must provide at least four bytes. */
int jrogue_utf8_encode_scalar(unsigned int cp, char out[4]);

/* Legacy name retained for the existing Rogue callers. */
int mbstrlen(const char *text);

#endif /* JROGUE_UNICODE_TEXT_H */
