/*****************************************************************************
 * \file      adt_utf8.h
 * \author    Conny Gustafsson
 * \date      2026-12-20
 * \brief     Zero-heap RFC-3629 UTF-8 validation and code point decoding
 *
 * Copyright (c) 2026 Conny Gustafsson
 * SPDX-License-Identifier: MIT
 * See LICENSE in project root for full license terms.
 ******************************************************************************/
#ifndef ADT_UTF8_H__
#define ADT_UTF8_H__

//////////////////////////////////////////////////////////////////////////////
// INCLUDES
//////////////////////////////////////////////////////////////////////////////
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

//////////////////////////////////////////////////////////////////////////////
// PUBLIC CONSTANTS AND DATA TYPES
//////////////////////////////////////////////////////////////////////////////
#define ADT_UTF8_INVALID_ARGUMENT (-1)
#define ADT_UTF8_INVALID_ENCODING (-2)

//////////////////////////////////////////////////////////////////////////////
// PUBLIC FUNCTION PROTOTYPES
//////////////////////////////////////////////////////////////////////////////

/**
 * \brief Decodes a single RFC-3629 UTF-8 code point from the start of a buffer.
 *
 * \param str_buf Pointer to UTF-8 bytes.
 * \param buf_len Number of bytes available at str_buf.
 * \param code_point Receives the decoded Unicode scalar value on success.
 * \return Number of bytes consumed (1..4), 0 if buf_len is too short to complete
 *         a valid sequence, ADT_UTF8_INVALID_ARGUMENT on invalid arguments, or
 *         ADT_UTF8_INVALID_ENCODING on malformed UTF-8 (overlong sequences,
 *         UTF-16 surrogates, out-of-range code points, or bad continuations).
 */
int32_t adt_utf8_read_code_point(const uint8_t *str_buf, int32_t buf_len, int *code_point);

/**
 * \brief Finds the first invalid RFC-3629 UTF-8 byte in a half-open range.
 *
 * \param begin First byte of the range.
 * \param end One past the last byte of the range.
 * \return NULL if every byte in [begin, end) forms valid UTF-8; otherwise a
 *         pointer to the first invalid byte (or begin if the range is invalid).
 */
const uint8_t *adt_utf8_find_invalid(const uint8_t *begin, const uint8_t *end);

/**
 * \brief Validates that a byte slice contains valid RFC-3629 UTF-8.
 *
 * \param data Pointer to the byte buffer (must not be NULL).
 * \param len Number of bytes to validate.
 * \return true if all len bytes form valid RFC-3629 UTF-8, false otherwise.
 */
bool adt_utf8_is_valid(const uint8_t *data, size_t len);

/* legacy alias */
#define adt_utf8_readCodePoint adt_utf8_read_code_point

#ifdef __cplusplus
}
#endif

#endif // ADT_UTF8_H__
