/*****************************************************************************
* \file      testsuite_adt_bytes.c
* \author    Conny Gustafsson
* \date      2019-08-13
* \brief     Unit tests for adt_bytes_t
*
* Copyright (c) 2019-2026 Conny Gustafsson
* SPDX-License-Identifier: MIT
* See LICENSE in project root for full license terms.
******************************************************************************/
//////////////////////////////////////////////////////////////////////////////
// INCLUDES
//////////////////////////////////////////////////////////////////////////////
#include "adt_bytearray.h"
#include "adt_bytes.h"
#include "test_common.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef MEM_LEAK_CHECK
#include "CMemLeak.h"
#endif

//////////////////////////////////////////////////////////////////////////////
// PRIVATE CONSTANTS AND DATA TYPES
//////////////////////////////////////////////////////////////////////////////
static void test_adt_bytes_new(CuTest *tc);
static void test_adt_bytes_new_cstr(CuTest *tc);
static void test_adt_bytes_length(CuTest *tc);
static void test_adt_bytes_const_data(CuTest *tc);
static void test_adt_bytes_bytearray(CuTest *tc);
static void test_adt_bytes_clone(CuTest *tc);
static void test_adt_bytes_vdelete(CuTest *tc);
static void test_adt_bytes_is_empty(CuTest *tc);
static void test_adt_bytes_data_equals(CuTest *tc);

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTION PROTOTYPES
//////////////////////////////////////////////////////////////////////////////

CuSuite *testsuite_adt_bytes(void) {
  CuSuite *suite = CuSuiteNew();

  SUITE_ADD_TEST(suite, test_adt_bytes_new);
  SUITE_ADD_TEST(suite, test_adt_bytes_new_cstr);
  SUITE_ADD_TEST(suite, test_adt_bytes_length);
  SUITE_ADD_TEST(suite, test_adt_bytes_const_data);
  SUITE_ADD_TEST(suite, test_adt_bytes_bytearray);
  SUITE_ADD_TEST(suite, test_adt_bytes_clone);
  SUITE_ADD_TEST(suite, test_adt_bytes_vdelete);
  SUITE_ADD_TEST(suite, test_adt_bytes_is_empty);
  SUITE_ADD_TEST(suite, test_adt_bytes_data_equals);

  return suite;
}

//////////////////////////////////////////////////////////////////////////////
// PRIVATE VARIABLES
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// PUBLIC FUNCTIONS
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTIONS
//////////////////////////////////////////////////////////////////////////////
static void test_adt_bytes_new(CuTest *tc) {
  uint8_t data[5] = {1, 2, 3, 4, 5};

  adt_bytes_t *bytes = adt_bytes_new(&data[0], sizeof(data));
  CuAssertPtrNotNull(tc, bytes);
  CuAssertUIntEquals(tc, 5, bytes->dataLen);
  CuAssertIntEquals(tc, 0, memcmp(&data[0], bytes->dataBuf, 5));
  adt_bytes_delete(bytes);
}

static void test_adt_bytes_new_cstr(CuTest *tc) {
  CuAssertPtrEquals(tc, NULL, adt_bytes_new_cstr(NULL));

  const char *str = "Testing bytes";
  adt_bytes_t *bytes = adt_bytes_new_cstr(str);
  CuAssertPtrNotNull(tc, bytes);
  CuAssertUIntEquals(tc, (uint32_t)strlen(str), adt_bytes_length(bytes));
  CuAssertIntEquals(tc, 0,
                    memcmp(str, adt_bytes_const_data(bytes), strlen(str)));
  adt_bytes_delete(bytes);
}

static void test_adt_bytes_length(CuTest *tc) {
  uint8_t data[5] = {1, 2, 3, 4, 5};

  adt_bytes_t *bytes = adt_bytes_new(&data[0], sizeof(data));
  CuAssertPtrNotNull(tc, bytes);
  CuAssertUIntEquals(tc, bytes->dataLen, adt_bytes_length(bytes));

  adt_bytes_delete(bytes);
}

static void test_adt_bytes_const_data(CuTest *tc) {
  uint8_t data[5] = {1, 2, 3, 4, 5};

  adt_bytes_t *bytes = adt_bytes_new(&data[0], sizeof(data));
  const uint8_t *p;
  CuAssertPtrNotNull(tc, bytes);
  p = adt_bytes_const_data(bytes);
  CuAssertPtrNotNull(tc, p);
  CuAssertIntEquals(tc, 0, memcmp(p, &data[0], sizeof(data)));
  adt_bytes_delete(bytes);
}

static void test_adt_bytes_bytearray(CuTest *tc) {
  uint8_t data[5] = {1, 2, 3, 4, 5};

  adt_bytes_t *bytes = adt_bytes_new(&data[0], sizeof(data));
  CuAssertPtrNotNull(tc, bytes);
  adt_bytearray_t *array = adt_bytes_bytearray(bytes);
  CuAssertPtrNotNull(tc, array);
  CuAssertUIntEquals(tc, 5, adt_bytearray_length(array));
  CuAssertIntEquals(tc, 0, memcmp(&data[0], adt_bytearray_data(array), 5));
  adt_bytearray_delete(array);
  adt_bytes_delete(bytes);
}

static void test_adt_bytes_clone(CuTest *tc) {
  uint8_t data[5] = {1, 2, 3, 4, 5};
  adt_bytes_t *bytes1 = adt_bytes_new(&data[0], sizeof(data));
  CuAssertPtrNotNull(tc, bytes1);
  adt_bytes_t *bytes2 = adt_bytes_clone(bytes1);
  CuAssertPtrNotNull(tc, bytes2);
  CuAssertUIntEquals(tc, 5, adt_bytes_length(bytes2));
  CuAssertIntEquals(tc, 0, memcmp(&data[0], adt_bytes_const_data(bytes2), 5));
  CuAssertTrue(tc, adt_bytes_equals(bytes1, bytes2));

  adt_bytes_delete(bytes1);
  adt_bytes_delete(bytes2);
}

static void test_adt_bytes_vdelete(CuTest *tc) {
  adt_bytes_t *bytes = adt_bytes_new_cstr("cleanup");
  CuAssertUIntEquals(tc, 7, adt_bytes_length(bytes));
  adt_bytes_vdelete((void *)bytes);
}

static void test_adt_bytes_is_empty(CuTest *tc) {
  CuAssertTrue(tc, adt_bytes_is_empty(NULL));

  adt_bytes_t *empty = adt_bytes_new(NULL, 0);
  CuAssertPtrNotNull(tc, empty);
  CuAssertTrue(tc, adt_bytes_is_empty(empty));

  adt_bytes_t *non_empty = adt_bytes_new_cstr("abc");
  CuAssertPtrNotNull(tc, non_empty);
  CuAssertTrue(tc, !adt_bytes_is_empty(non_empty));

  adt_bytes_delete(empty);
  adt_bytes_delete(non_empty);
}

static void test_adt_bytes_data_equals(CuTest *tc) {
  const uint8_t data[] = {10, 20, 30, 40};
  const uint8_t diff[] = {10, 20, 99, 40};

  adt_bytes_t *bytes = adt_bytes_new(data, sizeof(data));
  adt_bytes_t *empty1 = adt_bytes_new(NULL, 0);
  adt_bytes_t *empty2 = adt_bytes_new(NULL, 0);
  CuAssertPtrNotNull(tc, bytes);
  CuAssertPtrNotNull(tc, empty1);
  CuAssertPtrNotNull(tc, empty2);

  CuAssertTrue(tc, adt_bytes_equals(empty1, empty2));
  CuAssertTrue(tc, adt_bytes_data_equals(empty1, NULL, 0));
  CuAssertTrue(tc, adt_bytes_data_equals(empty1, data, 0));
  CuAssertTrue(tc, !adt_bytes_data_equals(empty1, data, 1));

  CuAssertTrue(tc, !adt_bytes_data_equals(NULL, data, sizeof(data)));
  CuAssertTrue(tc, !adt_bytes_data_equals(bytes, NULL, sizeof(data)));
  CuAssertTrue(tc, adt_bytes_data_equals(bytes, data, sizeof(data)));
  CuAssertTrue(tc, !adt_bytes_data_equals(bytes, diff, sizeof(diff)));
  CuAssertTrue(tc, !adt_bytes_data_equals(bytes, data, sizeof(data) - 1));

  adt_bytes_delete(bytes);
  adt_bytes_delete(empty1);
  adt_bytes_delete(empty2);
}
