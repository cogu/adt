/*****************************************************************************
 * \file      testsuite_adt_utf8.c
 * \author    Conny Gustafsson
 * \date      2026-12-20
 * \brief     Unit tests for adt_utf8 validation and code point decoding
 *
 * Copyright (c) 2026 Conny Gustafsson
 * SPDX-License-Identifier: MIT
 * See LICENSE in project root for full license terms.
 ******************************************************************************/

//////////////////////////////////////////////////////////////////////////////
// INCLUDES
//////////////////////////////////////////////////////////////////////////////
#include "adt_utf8.h"
#include "test_common.h"
#include <string.h>

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTION PROTOTYPES
//////////////////////////////////////////////////////////////////////////////
static void test_utf8_is_valid_ascii_and_multibyte(CuTest *tc);
static void test_utf8_is_valid_rejects_malformed_sequences(CuTest *tc);
static void test_utf8_find_invalid_positions(CuTest *tc);
static void test_utf8_read_code_point_boundaries(CuTest *tc);

//////////////////////////////////////////////////////////////////////////////
// PUBLIC FUNCTIONS
//////////////////////////////////////////////////////////////////////////////
CuSuite *testsuite_adt_utf8(void)
{
  CuSuite *suite = CuSuiteNew();

  SUITE_ADD_TEST(suite, test_utf8_is_valid_ascii_and_multibyte);
  SUITE_ADD_TEST(suite, test_utf8_is_valid_rejects_malformed_sequences);
  SUITE_ADD_TEST(suite, test_utf8_find_invalid_positions);
  SUITE_ADD_TEST(suite, test_utf8_read_code_point_boundaries);

  return suite;
}

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTIONS
//////////////////////////////////////////////////////////////////////////////
static void test_utf8_is_valid_ascii_and_multibyte(CuTest *tc)
{
  const uint8_t empty[] = {0u};
  CuAssertFalse(tc, adt_utf8_is_valid(NULL, 0u));
  CuAssertFalse(tc, adt_utf8_is_valid(NULL, 4u));
  CuAssertTrue(tc, adt_utf8_is_valid(empty, 0u));
  // RFC-3629 allows U+0000 inside explicit-length slices
  CuAssertTrue(tc, adt_utf8_is_valid(empty, 1u));

  const char *ascii = "Hello, APX 1.3!";
  CuAssertTrue(tc, adt_utf8_is_valid((const uint8_t *)ascii, strlen(ascii)));

  // 2-byte (ö U+00F6), 3-byte (€ U+20AC), 4-byte (😀 U+1F600)
  const uint8_t multibyte[] = {
    'G', 0xC3u, 0xB6u, 't', 'e', 'b', 'o', 'r', 'g', ' ', 0xE2u, 0x82u, 0xACu, ' ', 0xF0u, 0x9Fu, 0x98u, 0x80u};
  CuAssertTrue(tc, adt_utf8_is_valid(multibyte, sizeof(multibyte)));

  // Boundary scalar values: U+007F, U+0080, U+07FF, U+0800, U+D7FF, U+E000, U+FFFF, U+10000, U+10FFFF
  const uint8_t boundaries[] = {
    0x7Fu,
    0xC2u,
    0x80u,
    0xDFu,
    0xBFu,
    0xE0u,
    0xA0u,
    0x80u,
    0xEDu,
    0x9Fu,
    0xBFu,
    0xEEu,
    0x80u,
    0x80u,
    0xEFu,
    0xBFu,
    0xBFu,
    0xF0u,
    0x90u,
    0x80u,
    0x80u,
    0xF4u,
    0x8Fu,
    0xBFu,
    0xBFu,
  };
  CuAssertTrue(tc, adt_utf8_is_valid(boundaries, sizeof(boundaries)));
}

static void test_utf8_is_valid_rejects_malformed_sequences(CuTest *tc)
{
  const uint8_t lone_cont[] = {0x80u};
  const uint8_t invalid_lead_c0[] = {0xC0u, 0xAFu};
  const uint8_t invalid_lead_c1[] = {0xC1u, 0xBFu};
  const uint8_t overlong_3byte[] = {0xE0u, 0x9Fu, 0xBFu};
  const uint8_t surrogate_start[] = {0xEDu, 0xA0u, 0x80u};
  const uint8_t surrogate_end[] = {0xEDu, 0xBFu, 0xBFu};
  const uint8_t overlong_4byte[] = {0xF0u, 0x8Fu, 0xBFu, 0xBFu};
  const uint8_t above_max[] = {0xF4u, 0x90u, 0x80u, 0x80u};
  const uint8_t invalid_lead_f5[] = {0xF5u, 0x80u, 0x80u, 0x80u};
  const uint8_t trunc_2byte[] = {0xC3u};
  const uint8_t trunc_3byte[] = {0xE2u, 0x82u};
  const uint8_t trunc_4byte[] = {0xF0u, 0x9Fu, 0x98u};
  const uint8_t bad_cont[] = {0xC3u, 'A'};

  CuAssertFalse(tc, adt_utf8_is_valid(lone_cont, sizeof(lone_cont)));
  CuAssertFalse(tc, adt_utf8_is_valid(invalid_lead_c0, sizeof(invalid_lead_c0)));
  CuAssertFalse(tc, adt_utf8_is_valid(invalid_lead_c1, sizeof(invalid_lead_c1)));
  CuAssertFalse(tc, adt_utf8_is_valid(overlong_3byte, sizeof(overlong_3byte)));
  CuAssertFalse(tc, adt_utf8_is_valid(surrogate_start, sizeof(surrogate_start)));
  CuAssertFalse(tc, adt_utf8_is_valid(surrogate_end, sizeof(surrogate_end)));
  CuAssertFalse(tc, adt_utf8_is_valid(overlong_4byte, sizeof(overlong_4byte)));
  CuAssertFalse(tc, adt_utf8_is_valid(above_max, sizeof(above_max)));
  CuAssertFalse(tc, adt_utf8_is_valid(invalid_lead_f5, sizeof(invalid_lead_f5)));
  CuAssertFalse(tc, adt_utf8_is_valid(trunc_2byte, sizeof(trunc_2byte)));
  CuAssertFalse(tc, adt_utf8_is_valid(trunc_3byte, sizeof(trunc_3byte)));
  CuAssertFalse(tc, adt_utf8_is_valid(trunc_4byte, sizeof(trunc_4byte)));
  CuAssertFalse(tc, adt_utf8_is_valid(bad_cont, sizeof(bad_cont)));
}

static void test_utf8_find_invalid_positions(CuTest *tc)
{
  const uint8_t buf[] = {'A', 'B', 0xC3u, 'X', 'Y'};
  CuAssertPtrEquals(tc, (void *)(buf + 3), (void *)adt_utf8_find_invalid(buf, buf + sizeof(buf)));

  const uint8_t bad_lead[] = {'O', 'K', 0xFFu};
  CuAssertPtrEquals(tc, (void *)(bad_lead + 2), (void *)adt_utf8_find_invalid(bad_lead, bad_lead + sizeof(bad_lead)));

  const uint8_t ok[] = {'O', 'K', 0xC3u, 0xA5u};
  CuAssertPtrEquals(tc, NULL, (void *)adt_utf8_find_invalid(ok, ok + sizeof(ok)));

  // Reversed range returns begin
  CuAssertPtrEquals(tc, (void *)(ok + 2), (void *)adt_utf8_find_invalid(ok + 2, ok));
}

static void test_utf8_read_code_point_boundaries(CuTest *tc)
{
  int cp = 0;
  const uint8_t emoji[] = {0xF0u, 0x9Fu, 0x98u, 0x80u};
  CuAssertIntEquals(tc, ADT_UTF8_INVALID_ARGUMENT, adt_utf8_read_code_point(NULL, 4, &cp));
  CuAssertIntEquals(tc, ADT_UTF8_INVALID_ARGUMENT, adt_utf8_read_code_point(emoji, -1, &cp));
  CuAssertIntEquals(tc, ADT_UTF8_INVALID_ARGUMENT, adt_utf8_read_code_point(emoji, 4, NULL));
  CuAssertIntEquals(tc, 0, adt_utf8_read_code_point(emoji, 0, &cp));
  CuAssertIntEquals(tc, 0, adt_utf8_read_code_point(emoji, 3, &cp));
  CuAssertIntEquals(tc, 4, adt_utf8_read_code_point(emoji, 4, &cp));
  CuAssertIntEquals(tc, 0x1F600, cp);
}
