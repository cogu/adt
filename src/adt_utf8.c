/*****************************************************************************
 * \file      adt_utf8.c
 * \author    Conny Gustafsson
 * \date      2026-12-20
 * \brief     Zero-heap RFC-3629 UTF-8 validation and code point decoding
 *
 * Copyright (c) 2026 Conny Gustafsson
 * SPDX-License-Identifier: MIT
 * See LICENSE in project root for full license terms.
 ******************************************************************************/

//////////////////////////////////////////////////////////////////////////////
// INCLUDES
//////////////////////////////////////////////////////////////////////////////
#include "adt_utf8.h"

//////////////////////////////////////////////////////////////////////////////
// PUBLIC FUNCTIONS
//////////////////////////////////////////////////////////////////////////////

int32_t adt_utf8_read_code_point(const uint8_t *str_buf, int32_t buf_len, int *code_point)
{
  if ((str_buf == NULL) || (buf_len < 0) || (code_point == NULL))
  {
    return ADT_UTF8_INVALID_ARGUMENT;
  }
  if (buf_len == 0)
  {
    return 0;
  }

  const uint8_t lead = str_buf[0];
  if (lead < 0x80u)
  {
    *code_point = (int)lead;
    return 1;
  }

  int32_t expected_len = 0;
  uint32_t tmp = 0u;
  if ((lead >= 0xC2u) && (lead <= 0xDFu))
  {
    expected_len = 2;
    tmp = (uint32_t)(lead & 0x1Fu);
  }
  else if ((lead >= 0xE0u) && (lead <= 0xEFu))
  {
    expected_len = 3;
    tmp = (uint32_t)(lead & 0x0Fu);
  }
  else if ((lead >= 0xF0u) && (lead <= 0xF4u))
  {
    expected_len = 4;
    tmp = (uint32_t)(lead & 0x07u);
  }
  else
  {
    return ADT_UTF8_INVALID_ENCODING;
  }

  const int32_t check_len = (buf_len < expected_len) ? buf_len : expected_len;
  for (int32_t i = 1; i < check_len; i++)
  {
    const uint8_t cont = str_buf[i];
    if ((cont & 0xC0u) != 0x80u)
    {
      return ADT_UTF8_INVALID_ENCODING;
    }
    if (i == 1)
    {
      if (((lead == 0xE0u) && (cont < 0xA0u)) || ((lead == 0xEDu) && (cont > 0x9Fu)) ||
        ((lead == 0xF0u) && (cont < 0x90u)) || ((lead == 0xF4u) && (cont > 0x8Fu)))
      {
        return ADT_UTF8_INVALID_ENCODING;
      }
    }
    tmp = (tmp << 6u) | (uint32_t)(cont & 0x3Fu);
  }

  if (buf_len < expected_len)
  {
    return 0; // not enough bytes in buffer, try again later
  }

  *code_point = (int)tmp;
  return expected_len;
}

const uint8_t *adt_utf8_find_invalid(const uint8_t *begin, const uint8_t *end)
{
  if ((begin == NULL) || (end == NULL) || (begin > end))
  {
    return begin;
  }

  const uint8_t *p = begin;
  while (p < end)
  {
    const uint8_t lead = *p;
    if (lead < 0x80u)
    {
      p++;
      continue;
    }

    size_t const remain = (size_t)(end - p);
    int32_t const chunk_len = (remain > 4u) ? 4 : (int32_t)remain;
    int code_point = 0;
    int32_t const seq_len = adt_utf8_read_code_point(p, chunk_len, &code_point);
    if (seq_len <= 0)
    {
      // Point to the first bad continuation byte if the lead byte was valid
      // and a continuation byte failed; otherwise point to the lead byte.
      size_t expected_len = 0u;
      if ((lead >= 0xC2u) && (lead <= 0xDFu))
      {
        expected_len = 2u;
      }
      else if ((lead >= 0xE0u) && (lead <= 0xEFu))
      {
        expected_len = 3u;
      }
      else if ((lead >= 0xF0u) && (lead <= 0xF4u))
      {
        expected_len = 4u;
      }
      if ((expected_len > 0u) && (remain >= expected_len))
      {
        for (size_t i = 1u; i < expected_len; ++i)
        {
          if ((p[i] & 0xC0u) != 0x80u)
          {
            return p + i;
          }
        }
      }
      return p;
    }
    p += (size_t)seq_len;
  }
  return NULL;
}

bool adt_utf8_is_valid(const uint8_t *data, size_t len)
{
  if (data == NULL)
  {
    return false;
  }
  return adt_utf8_find_invalid(data, data + len) == NULL;
}
