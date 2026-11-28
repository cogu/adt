/*****************************************************************************
* \file      testsuite_adt_str.c
* \author    Conny Gustafsson
* \date      2014-08-07
* \brief     Unit tests for adt_str
*
* Copyright (c) 2014-2026 Conny Gustafsson
* SPDX-License-Identifier: MIT
* See LICENSE in project root for full license terms.
******************************************************************************/
//////////////////////////////////////////////////////////////////////////////
#include <assert.h>
#include <setjmp.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "test_common.h"
#include "adt_str.h"
#include "adt_bytes.h"
#ifdef MEM_LEAK_CHECK
#include "CMemLeak.h"
#endif

//////////////////////////////////////////////////////////////////////////////
// PRIVATE CONSTANTS AND DATA TYPES
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTION PROTOTYPES
//////////////////////////////////////////////////////////////////////////////
static void test_adt_str_create(CuTest *tc);
static void test_adt_str_reserve(CuTest *tc);
static void test_adt_str_set_cstr(CuTest *tc);
static void test_adt_str_new_cstr(CuTest *tc);
static void test_adt_str_set_bstr(CuTest *tc);
static void test_adt_str_new_bstr(CuTest *tc);
static void test_adt_str_set(CuTest *tc);
static void test_adt_str_set_bstr_utf8(CuTest *tc);
static void test_adt_str_set_cstr_utf8(CuTest *tc);
static void test_adt_str_clone(CuTest *tc);
static void test_adt_str_append_cstr(CuTest *tc);
static void test_adt_str_append_cstr_utf8(CuTest *tc);
static void test_adt_str_append_bstr(CuTest *tc);
static void test_adt_str_append_bstr_utf8(CuTest *tc);
static void test_adt_str_append(CuTest *tc);
static void test_adt_str_push(CuTest *tc);
static void test_adt_str_pop(CuTest *tc);
static void test_adt_str_charAt(CuTest* tc);
static void test_adt_utf8_readCodePoint1(CuTest* tc);
static void test_adt_utf8_readCodePoint2(CuTest* tc);
static void test_adt_utf8_readCodePoint3(CuTest* tc);
static void test_adt_utf8_readCodePoint4(CuTest* tc);
static void test_adt_utf8_checkEncoding_ascii(CuTest* tc);
static void test_adt_utf8_checkEncoding_utf8(CuTest* tc);
static void test_adt_utf8_checkEncodingAndSize(CuTest* tc);
static void test_adt_str_equal_cstr(CuTest* tc);
static void test_adt_str_lt_utf8(CuTest* tc);
static void test_adt_str_new_byterray(CuTest* tc);
static void test_adt_str_bytearray(CuTest* tc);
static void test_adt_str_bytes(CuTest* tc);
static void test_adt_str_clear(CuTest* tc);
static void test_adt_adding_nulls_at_end_shall_not_be_part_of_length(CuTest* tc);
static void test_adt_str_append_bstr_containing_nulls_at_end(CuTest* tc);
static void test_adt_str_vdelete(CuTest* tc);
static void test_adt_str_last_error(CuTest* tc);
static void test_adt_utf8_readCodePoint_invalid(CuTest* tc);
static void test_adt_utf8_checkEncodingAndSize_invalid(CuTest* tc);
static void test_adt_str_invalid_utf8_rejected(CuTest* tc);
static void test_adt_str_append_self_and_overflow(CuTest* tc);
static void test_adt_str_push_code_point(CuTest* tc);

//////////////////////////////////////////////////////////////////////////////
// PRIVATE VARIABLES
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// PUBLIC FUNCTIONS
//////////////////////////////////////////////////////////////////////////////
CuSuite* testsuite_adt_str(void)
{
   CuSuite* suite = CuSuiteNew();

   SUITE_ADD_TEST(suite, test_adt_str_create);
   SUITE_ADD_TEST(suite, test_adt_str_reserve);
   SUITE_ADD_TEST(suite, test_adt_str_set_cstr);
   SUITE_ADD_TEST(suite, test_adt_str_new_cstr);
   SUITE_ADD_TEST(suite, test_adt_str_set_bstr);
   SUITE_ADD_TEST(suite, test_adt_str_new_bstr);
   SUITE_ADD_TEST(suite, test_adt_str_set);
   SUITE_ADD_TEST(suite, test_adt_str_set_bstr_utf8);
   SUITE_ADD_TEST(suite, test_adt_str_set_cstr_utf8);
   SUITE_ADD_TEST(suite, test_adt_str_clone);
   SUITE_ADD_TEST(suite, test_adt_str_append_cstr);
   SUITE_ADD_TEST(suite, test_adt_str_append_cstr_utf8);
   SUITE_ADD_TEST(suite, test_adt_str_append_bstr);
   SUITE_ADD_TEST(suite, test_adt_str_append_bstr_utf8);
   SUITE_ADD_TEST(suite, test_adt_str_append);
   SUITE_ADD_TEST(suite, test_adt_str_push);
   SUITE_ADD_TEST(suite, test_adt_str_pop);
   SUITE_ADD_TEST(suite, test_adt_str_charAt);
   SUITE_ADD_TEST(suite, test_adt_utf8_readCodePoint1);
   SUITE_ADD_TEST(suite, test_adt_utf8_readCodePoint2);
   SUITE_ADD_TEST(suite, test_adt_utf8_readCodePoint3);
   SUITE_ADD_TEST(suite, test_adt_utf8_readCodePoint4);
   SUITE_ADD_TEST(suite, test_adt_utf8_checkEncoding_ascii);
   SUITE_ADD_TEST(suite, test_adt_utf8_checkEncoding_utf8);
   SUITE_ADD_TEST(suite, test_adt_utf8_checkEncodingAndSize);
   SUITE_ADD_TEST(suite, test_adt_str_equal_cstr);
   SUITE_ADD_TEST(suite, test_adt_str_lt_utf8);
   SUITE_ADD_TEST(suite, test_adt_str_new_byterray);
   SUITE_ADD_TEST(suite, test_adt_str_bytearray);
   SUITE_ADD_TEST(suite, test_adt_str_bytes);
   SUITE_ADD_TEST(suite, test_adt_str_clear);
   SUITE_ADD_TEST(suite, test_adt_adding_nulls_at_end_shall_not_be_part_of_length);
   SUITE_ADD_TEST(suite, test_adt_str_append_bstr_containing_nulls_at_end);
   SUITE_ADD_TEST(suite, test_adt_str_vdelete);
   SUITE_ADD_TEST(suite, test_adt_str_last_error);
   SUITE_ADD_TEST(suite, test_adt_utf8_readCodePoint_invalid);
   SUITE_ADD_TEST(suite, test_adt_utf8_checkEncodingAndSize_invalid);
   SUITE_ADD_TEST(suite, test_adt_str_invalid_utf8_rejected);
   SUITE_ADD_TEST(suite, test_adt_str_append_self_and_overflow);
   SUITE_ADD_TEST(suite, test_adt_str_push_code_point);


   return suite;
}
//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTIONS
//////////////////////////////////////////////////////////////////////////////

static void test_adt_str_create(CuTest *tc)
{
   adt_str_t str;
   adt_str_create(&str);
   CuAssertPtrEquals(tc, NULL, str.pAlloc);
   CuAssertIntEquals(tc, 0, str.s32Cur);
   CuAssertIntEquals(tc, 0, str.s32Size);
}

static void test_adt_str_reserve(CuTest *tc)
{
   adt_str_t *str = adt_str_new();
   CuAssertPtrNotNull(tc, str);
   CuAssertIntEquals(tc, 0, str->s32Size);

   //negative length shall yield error
   CuAssertIntEquals(tc, ADT_INVALID_ARGUMENT_ERROR, adt_str_reserve(str, -1));
   CuAssertIntEquals(tc, 0, str->s32Size);

   //length 0 shall reserve 16 bytes
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_reserve(str, 0));
   CuAssertIntEquals(tc, 16, str->s32Size);

   //length 1 shall reserve 16 bytes
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_reserve(str, 1));
   CuAssertIntEquals(tc, 16, str->s32Size);

   //length 16 shall reserve 64 bytes
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_reserve(str, 16));
   CuAssertIntEquals(tc, 64, str->s32Size);

   //length 64 shall reserve 256 bytes
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_reserve(str, 64));
   CuAssertIntEquals(tc, 256, str->s32Size);

   //length 256 shall reserve 1024 bytes
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_reserve(str, 256));
   CuAssertIntEquals(tc, 1024, str->s32Size);

   adt_str_delete(str);
}

static void test_adt_str_set_cstr(CuTest *tc)
{
   const char *cstr1 = "Hello";
   const char *cstr2 = "World!";
   adt_str_t *str = adt_str_new();
   CuAssertPtrNotNull(tc, str);

   adt_str_set_cstr(str, cstr1);
   CuAssertIntEquals(tc, 5, adt_str_size(str));
   CuAssertIntEquals(tc, 0, memcmp(str->pAlloc, cstr1, str->s32Cur));

   adt_str_set_cstr(str, cstr2);
   CuAssertIntEquals(tc, 6, adt_str_size(str));
   CuAssertIntEquals(tc, 0, memcmp(str->pAlloc, cstr2, str->s32Cur));

   adt_str_delete(str);
}

static void test_adt_str_new_cstr(CuTest *tc)
{
   const char *cstr1 = "Hello";

   adt_str_t *str1 = adt_str_new_cstr(cstr1);

   CuAssertPtrNotNull(tc, str1);


   CuAssertIntEquals(tc, 5, adt_str_size(str1));
   CuAssertIntEquals(tc, 0, memcmp(str1->pAlloc, cstr1, str1->s32Cur));

   adt_str_delete(str1);
}

static void test_adt_str_set_bstr(CuTest *tc)
{
   char buf[20];
   const char *a, *b, *c, *d;
   adt_str_t *str1 = adt_str_new();
   adt_str_t *str2 = adt_str_new();
   CuAssertPtrNotNull(tc, str1);
   CuAssertPtrNotNull(tc, str2);

   strcpy(buf, "Hello World!");
   a=buf, b=buf+5;
   c=buf+6, d=buf+12;

   adt_str_set_bstr(str1, (const uint8_t*) a, (const uint8_t*) b);
   adt_str_set_bstr(str2, (const uint8_t*) c, (const uint8_t*) d);
   CuAssertIntEquals(tc, 5, str1->s32Cur);
   CuAssertIntEquals(tc, 6, str2->s32Cur);
   CuAssertIntEquals(tc, 0, memcmp(str1->pAlloc, a, 5));
   CuAssertIntEquals(tc, 0, memcmp(str2->pAlloc, c, 6));
   adt_str_delete(str1);
   adt_str_delete(str2);
}

static void test_adt_str_new_bstr(CuTest *tc)
{
   char buf[20];
   const char *a, *b, *c, *d;
   adt_str_t *str1, *str2;

   strcpy(buf, "Hello World!");
   a=buf, b=buf+5;
   c=buf+6, d=buf+12;

   str1 = adt_str_new_bstr((const uint8_t*) a, (const uint8_t*) b);
   str2 = adt_str_new_bstr((const uint8_t*) c, (const uint8_t*) d);
   CuAssertPtrNotNull(tc, str1);
   CuAssertPtrNotNull(tc, str2);
   CuAssertIntEquals(tc, 5, str1->s32Cur);
   CuAssertIntEquals(tc, 6, str2->s32Cur);
   CuAssertIntEquals(tc, 0, memcmp(str1->pAlloc, a, 5));
   CuAssertIntEquals(tc, 0, memcmp(str2->pAlloc, c, 6));
   adt_str_delete(str1);
   adt_str_delete(str2);
}

static void test_adt_str_set(CuTest *tc)
{
   char buf[20];
   const char *a, *b;
   adt_str_t invalidSource;
   adt_str_t *str1 = adt_str_new();
   adt_str_t *str2 = adt_str_new();
   CuAssertPtrNotNull(tc, str1);
   CuAssertPtrNotNull(tc, str2);

   strcpy(buf, "Hello World!");
   a=buf, b=buf+strlen(buf);

   adt_str_set_bstr(str1, (const uint8_t*) a, (const uint8_t*) b);
   adt_str_set(str2, str1);
   CuAssertIntEquals(tc, 12, str1->s32Cur);
   CuAssertIntEquals(tc, 12, str2->s32Cur);
   CuAssertIntEquals(tc, 0, memcmp(str1->pAlloc, &buf[0], str1->s32Cur));
   CuAssertIntEquals(tc, 0, memcmp(str2->pAlloc, &buf[0], str2->s32Cur));
   CuAssertTrue(tc, str1->pAlloc != str2->pAlloc);

   adt_str_create(&invalidSource);
   invalidSource.s32Cur = 1;
   CuAssertIntEquals(tc, ADT_INVALID_ARGUMENT_ERROR, adt_str_set(str2, &invalidSource));
   CuAssertIntEquals(tc, 12, str2->s32Cur);
   CuAssertIntEquals(tc, 0, memcmp(str2->pAlloc, &buf[0], str2->s32Cur));

   adt_str_delete(str1);
   adt_str_delete(str2);
}

static void test_adt_str_set_bstr_utf8(CuTest *tc)
{
   const char *a, *b;
   const char *test1 = "Test \343\202\206";
   const char *test2 = "Test2";
   adt_str_t *str = adt_str_new();

   CuAssertIntEquals(tc, 0, str->s32Cur);
   CuAssertUIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(str));

   a=test1, b=a+strlen(test1);
   adt_str_set_bstr(str, (const uint8_t*) a, (const uint8_t*) b);

   CuAssertIntEquals(tc, 8, str->s32Cur);
   CuAssertUIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_getEncoding(str));

   a=test2, b=a+strlen(test2);
   adt_str_set_bstr(str, (const uint8_t*) a, (const uint8_t*) b);

   CuAssertIntEquals(tc, 5, str->s32Cur);
   //overwriting with ASCII string switches back to ASCII encoding
   CuAssertUIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(str));


   adt_str_delete(str);
}

static void test_adt_str_set_cstr_utf8(CuTest *tc)
{
   const char *test1 = "Test \343\202\206";
   const char *test2 = "Test2";
   adt_str_t *str = adt_str_new();

   CuAssertIntEquals(tc, 0, str->s32Cur);
   CuAssertUIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(str));

   adt_str_set_cstr(str, test1);

   CuAssertIntEquals(tc, 8, str->s32Cur);
   CuAssertUIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_getEncoding(str));


   adt_str_set_cstr(str, test2);

   CuAssertIntEquals(tc, 5, str->s32Cur);
   //overwriting with ASCII string switches back to ASCII encoding
   CuAssertUIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(str));


   adt_str_delete(str);
}


static void test_adt_str_clone(CuTest *tc)
{
   char buf[20];
   const char *a, *b;
   adt_str_t *str1 = adt_str_new();
   adt_str_t *str2;
   CuAssertPtrNotNull(tc, str1);

   strcpy(buf, "Hello World!");
   a=buf, b=buf+strlen(buf);

   adt_str_set_bstr(str1, (const uint8_t*) a, (const uint8_t*) b);
   str2 = adt_str_clone(str1);
   CuAssertPtrNotNull(tc, str2);
   CuAssertIntEquals(tc, 12, str1->s32Cur);
   CuAssertIntEquals(tc, 12, str2->s32Cur);
   CuAssertIntEquals(tc, 0, memcmp(str1->pAlloc, &buf[0], str1->s32Cur));
   CuAssertIntEquals(tc, 0, memcmp(str2->pAlloc, &buf[0], str2->s32Cur));
   CuAssertTrue(tc, str1->pAlloc != str2->pAlloc);
   adt_str_delete(str1);
   adt_str_delete(str2);
}

static void test_adt_str_append_cstr(CuTest *tc)
{
   adt_str_t *str = adt_str_new();
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append_cstr(str, "Hello"));
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append_cstr(str, " "));
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append_cstr(str, "World!"));
   CuAssertIntEquals(tc, 12, adt_str_size(str));
   CuAssertStrEquals(tc, "Hello World!", adt_str_cstr(str));
   adt_str_delete(str);
}

static void test_adt_str_append_bstr(CuTest *tc)
{
   char buf[20];
   const char *a, *b, *c, *d;
   adt_str_t *str;

   strcpy(buf, "Hello World!");
   a=buf, b=buf+5;
   c=buf+5, d=buf+12;
   str = adt_str_new();
   CuAssertPtrNotNull(tc, str);
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append_bstr(str, (const uint8_t*) a, (const uint8_t*) b));
   CuAssertIntEquals(tc, 5, adt_str_size(str));
   CuAssertStrEquals(tc, "Hello", adt_str_cstr(str));
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append_bstr(str, (const uint8_t*) c, (const uint8_t*) d));
   CuAssertIntEquals(tc, 12, adt_str_size(str));
   CuAssertStrEquals(tc, "Hello World!", adt_str_cstr(str));
   adt_str_delete(str);
}

static void test_adt_str_append(CuTest *tc)
{
   adt_str_t *str1;
   adt_str_t *str2;
   adt_str_t *str3;

   str1 = adt_str_new_cstr("Hello");
   str2 = adt_str_new_cstr(" ");
   str3 = adt_str_new_cstr("World!");
   CuAssertPtrNotNull(tc, str1);
   CuAssertPtrNotNull(tc, str2);
   CuAssertPtrNotNull(tc, str3);
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append(str1, str2));
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append(str1, str3));
   CuAssertIntEquals(tc, 12, adt_str_size(str1));
   CuAssertIntEquals(tc, 12, adt_str_length(str1));
   CuAssertStrEquals(tc, "Hello World!", adt_str_cstr(str1));
   adt_str_delete(str3);
   adt_str_delete(str2);
   adt_str_delete(str1);
}

static void test_adt_str_append_cstr_utf8(CuTest *tc)
{
   const char *test1 = "\327\220\327\206"; //\xD7\x90 \xD7\x86
   const char *test2 = "\327\252"; //\xD7\xAA
   adt_str_t *str = adt_str_new();

   adt_str_append_cstr(str, test1);
   CuAssertIntEquals(tc, 4, adt_str_size(str));
   CuAssertIntEquals(tc, 2, adt_str_length(str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_getEncoding(str));

   adt_str_append_cstr(str, test2);
   CuAssertIntEquals(tc, 6, adt_str_size(str));
   CuAssertIntEquals(tc, 3, adt_str_length(str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_getEncoding(str));

   adt_str_delete(str);
}

static void test_adt_str_append_bstr_utf8(CuTest *tc)
{
   const char *test1 = "\327\220\327\206"; //\xD7\x90 \xD7\x86
   const char *test2 = "\327\252"; //\xD7\xAA
   const char *a, *b;
   adt_str_t *str = adt_str_new();


   a = test1, b = a+strlen(test1);
   adt_str_append_bstr(str, (const uint8_t*) a, (const uint8_t*) b);
   CuAssertIntEquals(tc, 4, adt_str_size(str));
   CuAssertIntEquals(tc, 2, adt_str_length(str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_getEncoding(str));


   a = test2, b = a+strlen(test2);
   adt_str_append_bstr(str, (const uint8_t*) a, (const uint8_t*) b);
   CuAssertIntEquals(tc, 6, adt_str_size(str));
   CuAssertIntEquals(tc, 3, adt_str_length(str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_getEncoding(str));

   adt_str_delete(str);

}

static void test_adt_str_push(CuTest* tc){
   adt_str_t *str = adt_str_new();
   CuAssertPtrNotNull(tc, str);
   int i;
   int len = 0;
   for(i = 'A'; i <= 'Z'; i++){
      len++;
      adt_str_push(str,i);
      CuAssertIntEquals(tc, len, (int) strlen(adt_str_cstr(str)));
      CuAssertIntEquals(tc, len, adt_str_length(str));
   }

   CuAssertStrEquals(tc,"ABCDEFGHIJKLMNOPQRSTUVWXYZ",adt_str_cstr(str));

   adt_str_delete(str);
}

static void test_adt_str_pop(CuTest* tc){
   adt_str_t *str = adt_str_new();
   CuAssertPtrNotNull(tc, str);
   int i;
   int len = 26;
   adt_str_set_cstr(str,"ABCDEFGHIJKLMNOPQRSTUVWXYZ");
   for(i = 'Z'; i >= 'A'; i--){
      char c;
      len--;
      c = (char) adt_str_pop(str);
      CuAssertTrue(tc,len>=0);
      CuAssertIntEquals(tc, len, (int) strlen(adt_str_cstr(str)));
      CuAssertIntEquals(tc, len, adt_str_length(str));
      CuAssertIntEquals(tc, i, c);
   }
   CuAssertTrue(tc,len==0);
   CuAssertStrEquals(tc,"",adt_str_cstr(str));
   adt_str_delete(str);
}


static void test_adt_str_charAt(CuTest* tc){
   adt_str_t *str = adt_str_new_cstr("Hello");
   CuAssertPtrNotNull(tc, str);
   CuAssertIntEquals(tc,'H',adt_str_charAt(str,0));
   CuAssertIntEquals(tc,'e',adt_str_charAt(str,1));
   CuAssertIntEquals(tc,'l',adt_str_charAt(str,2));
   CuAssertIntEquals(tc,'l',adt_str_charAt(str,3));
   CuAssertIntEquals(tc,'o',adt_str_charAt(str,4));
   CuAssertIntEquals(tc,-1,adt_str_charAt(str,5));
   CuAssertIntEquals(tc,'o',adt_str_charAt(str,-1));
   CuAssertIntEquals(tc,'l',adt_str_charAt(str,-2));
   CuAssertIntEquals(tc,'l',adt_str_charAt(str,-3));
   CuAssertIntEquals(tc,'e',adt_str_charAt(str,-4));
   CuAssertIntEquals(tc,'H',adt_str_charAt(str,-5));
   CuAssertIntEquals(tc,-1,adt_str_charAt(str,-6));
   adt_str_delete(str);
}

static void test_adt_utf8_readCodePoint1(CuTest* tc)
{
   uint8_t str[1];
   const int32_t expectedSize = 1;
   int codePoint;

   str[0] = 0; //lowest codepoint using 1-byte encoding
   CuAssertIntEquals(tc, expectedSize, adt_utf8_readCodePoint(&str[0], expectedSize, &codePoint));
   CuAssertIntEquals(tc, 0, codePoint);

   str[0] = 127; //highest codepoint using 1-byte encoding
   CuAssertIntEquals(tc, expectedSize, adt_utf8_readCodePoint(&str[0], expectedSize, &codePoint));
   CuAssertIntEquals(tc, 127, codePoint);

}


static void test_adt_utf8_readCodePoint2(CuTest* tc)
{
   uint8_t str[2];
   const int32_t expectedSize = 2;
   int codePoint;

   str[0] = 0xC2, str[1] = 0x80; //lowest codepoint using 2-byte encoding
   CuAssertIntEquals(tc, expectedSize, adt_utf8_readCodePoint(&str[0], expectedSize, &codePoint));
   CuAssertIntEquals(tc, 128, codePoint);

   str[0] = 0xDF, str[1] = 0xbf; //highest codepoint using 2-byte encoding
   CuAssertIntEquals(tc, expectedSize, adt_utf8_readCodePoint(&str[0], expectedSize, &codePoint));
   CuAssertIntEquals(tc, 2047, codePoint);

}

static void test_adt_utf8_readCodePoint3(CuTest* tc)
{
   uint8_t str[3];
   const int32_t expectedSize = 3;
   int codePoint;

   str[0] = 0xe0, str[1] = 0xA0, str[2]  = 0x80; //lowest codepoint using 3-byte encoding
   CuAssertIntEquals(tc, expectedSize, adt_utf8_readCodePoint(&str[0], expectedSize, &codePoint));
   CuAssertIntEquals(tc, 2048, codePoint);

   str[0] = 0xef, str[1] = 0xbf, str[2]  = 0xbf; //highest codepoint using 3-byte encoding
   CuAssertIntEquals(tc, expectedSize, adt_utf8_readCodePoint(&str[0], expectedSize, &codePoint));
   CuAssertIntEquals(tc, 65535, codePoint);

}

static void test_adt_utf8_readCodePoint4(CuTest* tc)
{
   uint8_t str[4];
   const int32_t expectedSize = 4;
   int codePoint;

   str[0] = 0xf0, str[1] = 0x90, str[2]  = 0x80, str[3] = 0x80; //lowest codepoint using 4-byte encoding
   CuAssertIntEquals(tc, expectedSize, adt_utf8_readCodePoint(&str[0], expectedSize, &codePoint));
   CuAssertIntEquals(tc, 65536, codePoint);

   str[0] = 0xf4, str[1] = 0x8f, str[2]  = 0xbf, str[3] = 0xbf; //highest valid codepoint in unicode
   CuAssertIntEquals(tc, expectedSize, adt_utf8_readCodePoint(&str[0], expectedSize, &codePoint));
   CuAssertIntEquals(tc, 1114111, codePoint);

}

static void test_adt_utf8_checkEncoding_ascii(CuTest* tc)
{
   const char *test1 = "abc123";
   const char *test2 = "Hello World";
   const char *test3 = "Hello\r\nWorld\b";
   int32_t size;
   const uint8_t *test;
   int32_t strLen;

   test = (const uint8_t*) test1, strLen = (int32_t) strlen( (const char*) test);
   CuAssertIntEquals(tc, 6, strLen);
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_utf8_checkEncodingAndSize(test, strLen, &size));
   CuAssertIntEquals(tc, strLen, size);

   test = (const uint8_t*) test2, strLen = (int32_t) strlen( (const char*) test);
   CuAssertIntEquals(tc, 11, strLen);
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_utf8_checkEncodingAndSize(test, strLen, &size));
   CuAssertIntEquals(tc, strLen, size);

   test = (const uint8_t*) test3, strLen = (int32_t) strlen( (const char*) test);
   CuAssertIntEquals(tc, 13, strLen);
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_utf8_checkEncodingAndSize(test, strLen, &size));
   CuAssertIntEquals(tc, strLen, size);

}

static void test_adt_utf8_checkEncoding_utf8(CuTest* tc)
{
   int32_t size;
   const uint8_t test1[2] = {0302, 0241};
   const uint8_t test2[3] = {0343, 0202, 0206};
   const uint8_t test3[4] = {0360, 0237, 0245, 0214};

   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_utf8_checkEncodingAndSize(test1, sizeof(test1), &size));

   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_utf8_checkEncodingAndSize(test2, sizeof(test2), &size));

   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_utf8_checkEncodingAndSize(test3, sizeof(test3), &size));
}

static void test_adt_utf8_checkEncodingAndSize(CuTest* tc)
{
   const char *test1 = "Hello World";
   const char *test2 = "Test \343\202\206";
   int32_t size;
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_utf8_checkEncodingAndSize( (const uint8_t*) test1, 0, &size));
   CuAssertIntEquals(tc, 11, size);

   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_utf8_checkEncodingAndSize( (const uint8_t*) test2,  0, &size));
   CuAssertIntEquals(tc, 8, size);

}

static void test_adt_str_equal_cstr(CuTest* tc)
{
   const char *test1 = "Hello World\n";

   adt_str_t *str = adt_str_new();

   adt_str_set_cstr(str, test1);
   CuAssertTrue(tc, adt_str_equal_cstr(str, test1));

   adt_str_delete(str);

}

static void test_adt_str_lt_utf8(CuTest* tc)
{
   const char *left_cstr = "\113\303\266\160\145\156\150\141\155\156"; //Köpenhamn
   const char *right_cstr = "\113\303\266\160\151\156\147"; //Köping
   adt_str_t *left = adt_str_new_cstr(left_cstr);
   adt_str_t *right = adt_str_new_cstr(right_cstr);
   CuAssertPtrNotNull(tc, left);
   CuAssertPtrNotNull(tc, right);
   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_getEncoding(left));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_getEncoding(right));
   CuAssertIntEquals(tc, 9, adt_str_length(left));
   CuAssertIntEquals(tc, 6, adt_str_length(right));
   CuAssertTrue(tc, adt_str_lt(left, right)); //letter e is less than letter i in fourth code point

   adt_str_delete(left);
   adt_str_delete(right);
}

static void test_adt_str_new_byterray(CuTest* tc)
{
   const char *cstr = "\113\303\266\160\145\156\150\141\155\156"; //Köpenhamn
   adt_bytearray_t *tmpArray;
   adt_str_t *str;

   tmpArray = adt_bytearray_make_cstr(cstr);

   CuAssertPtrNotNull(tc, tmpArray);

   str = adt_str_new_bytearray(tmpArray);
   CuAssertPtrNotNull(tc, str);
   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_getEncoding(str));
   CuAssertIntEquals(tc, 9, adt_str_length(str));


   adt_str_delete(str);
   adt_bytearray_delete(tmpArray);
}

static void test_adt_str_bytearray(CuTest* tc)
{
   const char *cstr = "Test";
   adt_str_t *str;
   adt_bytearray_t *data;
   str = adt_str_new_cstr(cstr);
   CuAssertPtrNotNull(tc, str);

   data = adt_str_bytearray(str);
   CuAssertPtrNotNull(tc, data);
   CuAssertUIntEquals(tc, 4, adt_bytearray_length(data));
   CuAssertIntEquals(tc, 0, memcmp(cstr, adt_bytearray_data(data), 4));
   adt_bytearray_delete(data);
   adt_str_delete(str);
}

static void test_adt_str_bytes(CuTest* tc)
{
   const char *cstr = "Test";
   adt_str_t *str;
   adt_bytes_t *bytes;
   str = adt_str_new_cstr(cstr);
   CuAssertPtrNotNull(tc, str);

   bytes = adt_str_bytes(str);
   CuAssertPtrNotNull(tc, bytes);
   CuAssertUIntEquals(tc, 4, adt_bytes_length(bytes));
   CuAssertIntEquals(tc, 0, memcmp(cstr, adt_bytes_const_data(bytes), 4));
   adt_bytes_delete(bytes);
   adt_str_delete(str);
}

static void test_adt_str_clear(CuTest* tc)
{
   const char *test1 = "\327\220\327\206\327\252"; //\xD7\x90 \xD7\x86 \xD7\xAA
   const char *test2 = "Hello";
   adt_str_t *str = adt_str_new();

   adt_str_append_cstr(str, test1);
   CuAssertIntEquals(tc, 6, adt_str_size(str));
   CuAssertIntEquals(tc, 3, adt_str_length(str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_getEncoding(str));
   adt_str_clear(str);
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(str));
   adt_str_append_cstr(str, test2);
   CuAssertIntEquals(tc, 5, adt_str_size(str));
   CuAssertIntEquals(tc, 5, adt_str_length(str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(str));

   adt_str_delete(str);
}

static void test_adt_adding_nulls_at_end_shall_not_be_part_of_length(CuTest* tc)
{
   const uint8_t test1[6] = {'a', 'b', 'c', 0, 0, 0};
   const uint8_t test2[3] = {0, 0, 0};
   const uint8_t test3[3] = {'a', 0, 0};
   adt_str_t *str = adt_str_new();
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_set_bstr(str, test1, test1+sizeof(test1)));
   CuAssertIntEquals(tc, 3, adt_str_length(str));
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_set_bstr(str, test2, test2+sizeof(test2)));
   CuAssertIntEquals(tc, 0, adt_str_length(str));
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_set_bstr(str, test3, test3+sizeof(test3)));
   CuAssertIntEquals(tc, 1, adt_str_length(str));
   adt_str_delete(str);
}

static void test_adt_str_append_bstr_containing_nulls_at_end(CuTest* tc)
{
   const uint8_t test1[6] = {'a', 'b', 'c', 0, 0, 0};
   const uint8_t test2[3] = {0, 0, 0};
   const uint8_t test3[3] = {'a', 0, 0};
   adt_str_t *str = adt_str_new();
   CuAssertPtrNotNull(tc, str);
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append_bstr(str, test1, test1+sizeof(test1)));
   CuAssertIntEquals(tc, 3, adt_str_length(str));
   adt_str_clear(str);
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append_bstr(str, test2, test2+sizeof(test2)));
   CuAssertIntEquals(tc, 0, adt_str_length(str));
   adt_str_clear(str);
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append_bstr(str, test3, test3+sizeof(test3)));
   CuAssertIntEquals(tc, 1, adt_str_length(str));
   adt_str_delete(str);
}

static void test_adt_str_vdelete(CuTest* tc)
{
   adt_str_t *str = adt_str_new_cstr("testing vdelete");
   CuAssertPtrNotNull(tc, str);
   adt_str_vdelete((void*) str);
}

static void test_adt_str_last_error(CuTest* tc)
{
   adt_str_t str;
   adt_str_create(&str);

   // NULL self check
   CuAssertIntEquals(tc, ADT_INVALID_ARGUMENT_ERROR, adt_str_get_last_error(NULL));
   CuAssertIntEquals(tc, ADT_INVALID_ARGUMENT_ERROR, adt_str_getLastError(NULL));

   // Initial state is NO_ERROR
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_get_last_error(&str));
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_getLastError(&str));

   // Pop on empty string sets ADT_UNDERFLOW_ERROR
   CuAssertIntEquals(tc, -1, adt_str_pop(&str));
   CuAssertIntEquals(tc, ADT_UNDERFLOW_ERROR, adt_str_get_last_error(&str));
   CuAssertIntEquals(tc, ADT_UNDERFLOW_ERROR, adt_str_getLastError(&str));

   // Push resets to NO_ERROR
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_push(&str, 'A'));
   CuAssertIntEquals(tc, 'A', adt_str_charAt(&str, 0));
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_get_last_error(&str));

   // Out-of-bounds charAt sets ADT_INDEX_OUT_OF_BOUNDS_ERROR
   CuAssertIntEquals(tc, -1, adt_str_charAt(&str, 5));
   CuAssertIntEquals(tc, ADT_INDEX_OUT_OF_BOUNDS_ERROR, adt_str_get_last_error(&str));
   CuAssertIntEquals(tc, -1, adt_str_charAt(&str, -5));
   CuAssertIntEquals(tc, ADT_INDEX_OUT_OF_BOUNDS_ERROR, adt_str_get_last_error(&str));

   // Valid pop resets to NO_ERROR
   CuAssertIntEquals(tc, 'A', adt_str_pop(&str));
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_get_last_error(&str));

   // Clear resets last_error
   adt_str_clear(&str);
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_get_last_error(&str));

   adt_str_destroy(&str);
}

static void test_adt_utf8_readCodePoint_invalid(CuTest* tc)
{
   int codePoint = -1;
   const uint8_t dummy[1] = {'A'};

   // Invalid arguments
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ARGUMENT, adt_utf8_readCodePoint(NULL, 1, &codePoint));
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ARGUMENT, adt_utf8_readCodePoint(dummy, -1, &codePoint));
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ARGUMENT, adt_utf8_readCodePoint(dummy, 1, NULL));

   // Empty buffer returns 0
   CuAssertIntEquals(tc, 0, adt_utf8_readCodePoint(dummy, 0, &codePoint));

   // Invalid lead bytes (lone continuations, overlong 0xC0/0xC1, >0xF4)
   const uint8_t bad_leads[] = {0x80u, 0xBFu, 0xC0u, 0xC1u, 0xF5u, 0xFEu, 0xFFu};
   for (size_t i = 0u; i < sizeof(bad_leads); i++)
   {
      CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(&bad_leads[i], 1, &codePoint));
   }

   // Overlong encodings
   const uint8_t overlong2_a[2] = {0xC0u, 0x80u};
   const uint8_t overlong2_b[2] = {0xC1u, 0xBFu};
   const uint8_t overlong3_a[3] = {0xE0u, 0x80u, 0x80u};
   const uint8_t overlong3_b[3] = {0xE0u, 0x9Fu, 0xBFu};
   const uint8_t overlong4_a[4] = {0xF0u, 0x80u, 0x80u, 0x80u};
   const uint8_t overlong4_b[4] = {0xF0u, 0x8Fu, 0xBFu, 0xBFu};
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(overlong2_a, 2, &codePoint));
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(overlong2_b, 2, &codePoint));
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(overlong3_a, 3, &codePoint));
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(overlong3_b, 3, &codePoint));
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(overlong4_a, 4, &codePoint));
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(overlong4_b, 4, &codePoint));

   // UTF-16 surrogates (U+D800..U+DFFF)
   const uint8_t surr_low[3] = {0xEDu, 0xA0u, 0x80u};
   const uint8_t surr_high[3] = {0xEDu, 0xBFu, 0xBFu};
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(surr_low, 3, &codePoint));
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(surr_high, 3, &codePoint));

   // Above U+10FFFF
   const uint8_t above_max[4] = {0xF4u, 0x90u, 0x80u, 0x80u};
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(above_max, 4, &codePoint));

   // Invalid continuation bytes
   const uint8_t bad_cont2[2] = {0xC2u, 0x41u};
   const uint8_t bad_cont3[3] = {0xE3u, 0x82u, 0x41u};
   const uint8_t bad_cont4[4] = {0xF0u, 0x9Fu, 0x98u, 0x20u};
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(bad_cont2, 2, &codePoint));
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(bad_cont3, 3, &codePoint));
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(bad_cont4, 4, &codePoint));

   // Valid truncated prefixes return 0 (need more bytes)
   const uint8_t trunc2[1] = {0xC2u};
   const uint8_t trunc3[2] = {0xE3u, 0x82u};
   const uint8_t trunc4[3] = {0xF0u, 0x9Fu, 0x98u};
   CuAssertIntEquals(tc, 0, adt_utf8_readCodePoint(trunc2, 1, &codePoint));
   CuAssertIntEquals(tc, 0, adt_utf8_readCodePoint(trunc3, 2, &codePoint));
   CuAssertIntEquals(tc, 0, adt_utf8_readCodePoint(trunc4, 3, &codePoint));

   // Truncated but already invalid second byte returns ADT_UTF8_INVALID_ENCODING
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(overlong3_a, 2, &codePoint));
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(surr_low, 2, &codePoint));
   CuAssertIntEquals(tc, ADT_UTF8_INVALID_ENCODING, adt_utf8_readCodePoint(above_max, 2, &codePoint));
}

static void test_adt_utf8_checkEncodingAndSize_invalid(CuTest* tc)
{
   int32_t size = 99;
   const uint8_t lone_cont[2] = {0x80u, 0x00u};
   const uint8_t latin1_ae[3] = {0xE4u, 'a', 0x00u};
   const uint8_t overlong[3] = {0xC0u, 0x80u, 0x00u};
   const uint8_t surrogate[4] = {0xEDu, 0xA0u, 0x80u, 0x00u};
   const uint8_t above_max[5] = {0xF4u, 0x90u, 0x80u, 0x80u, 0x00u};
   const uint8_t trunc_cstr[2] = {0xC3u, 0x00u};
   const uint8_t trunc_bstr[2] = {0xE3u, 0x82u};
   const uint8_t bad_after_ascii[4] = {'a', 'b', 0xFFu, 0x00u};
   const uint8_t bad_after_utf8[4] = {0xC3u, 0xA4u, 0xFFu, 0x00u};

   CuAssertIntEquals(tc, ADT_STR_ENCODING_UNKNOWN, adt_utf8_checkEncodingAndSize(lone_cont, 0, &size));
   CuAssertIntEquals(tc, 0, size);

   CuAssertIntEquals(tc, ADT_STR_ENCODING_UNKNOWN, adt_utf8_checkEncodingAndSize(latin1_ae, 0, &size));
   CuAssertIntEquals(tc, 0, size);

   CuAssertIntEquals(tc, ADT_STR_ENCODING_UNKNOWN, adt_utf8_checkEncodingAndSize(overlong, 2, &size));
   CuAssertIntEquals(tc, 0, size);

   CuAssertIntEquals(tc, ADT_STR_ENCODING_UNKNOWN, adt_utf8_checkEncodingAndSize(surrogate, 3, &size));
   CuAssertIntEquals(tc, 0, size);

   CuAssertIntEquals(tc, ADT_STR_ENCODING_UNKNOWN, adt_utf8_checkEncodingAndSize(above_max, 4, &size));
   CuAssertIntEquals(tc, 0, size);

   CuAssertIntEquals(tc, ADT_STR_ENCODING_UNKNOWN, adt_utf8_checkEncodingAndSize(trunc_cstr, 0, &size));
   CuAssertIntEquals(tc, 0, size);

   CuAssertIntEquals(tc, ADT_STR_ENCODING_UNKNOWN, adt_utf8_checkEncodingAndSize(trunc_bstr, 2, &size));
   CuAssertIntEquals(tc, 0, size);

   CuAssertIntEquals(tc, ADT_STR_ENCODING_UNKNOWN, adt_utf8_checkEncodingAndSize(bad_after_ascii, 3, &size));
   CuAssertIntEquals(tc, 0, size);

   CuAssertIntEquals(tc, ADT_STR_ENCODING_UNKNOWN, adt_utf8_checkEncodingAndSize(bad_after_utf8, 3, &size));
   CuAssertIntEquals(tc, 0, size);
}

static void test_adt_str_invalid_utf8_rejected(CuTest* tc)
{
   const uint8_t bad_utf8[3] = {0xC3u, 0xA4u, 0xFFu};
   const uint8_t trunc_utf8[2] = {0xE3u, 0x82u};
   const char bad_cstr[4] = {(char)0xE4u, 'a', 'b', '\0'};
   adt_str_t *str = adt_str_new_cstr("initial");
   CuAssertPtrNotNull(tc, str);

   // Factories return NULL on invalid UTF-8
   CuAssertPtrEquals(tc, NULL, adt_str_new_bstr(bad_utf8, bad_utf8 + sizeof(bad_utf8)));
   CuAssertPtrEquals(tc, NULL, adt_str_new_cstr(bad_cstr));

   // Set and append reject invalid UTF-8 and leave original string untouched
   CuAssertIntEquals(tc, ADT_UNKNOWN_ENCODING_ERROR, adt_str_set_bstr(str, bad_utf8, bad_utf8 + sizeof(bad_utf8)));
   CuAssertStrEquals(tc, "initial", adt_str_cstr(str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(str));

   CuAssertIntEquals(tc, ADT_UNKNOWN_ENCODING_ERROR, adt_str_set_bstr(str, trunc_utf8, trunc_utf8 + sizeof(trunc_utf8)));
   CuAssertStrEquals(tc, "initial", adt_str_cstr(str));

   CuAssertIntEquals(tc, ADT_UNKNOWN_ENCODING_ERROR, adt_str_set_cstr(str, bad_cstr));
   CuAssertStrEquals(tc, "initial", adt_str_cstr(str));

   CuAssertIntEquals(tc, ADT_UNKNOWN_ENCODING_ERROR, adt_str_append_bstr(str, bad_utf8, bad_utf8 + sizeof(bad_utf8)));
   CuAssertStrEquals(tc, "initial", adt_str_cstr(str));

   CuAssertIntEquals(tc, ADT_UNKNOWN_ENCODING_ERROR, adt_str_append_cstr(str, bad_cstr));
   CuAssertStrEquals(tc, "initial", adt_str_cstr(str));

   // Overwriting with empty cstr or bstr clears string and resets encoding
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_set_cstr(str, "Malm\xC3\xB6"));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_getEncoding(str));
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_set_cstr(str, ""));
   CuAssertIntEquals(tc, 0, adt_str_size(str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(str));

   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_set_cstr(str, "Malm\xC3\xB6"));
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_set_bstr(str, bad_utf8, bad_utf8));
   CuAssertIntEquals(tc, 0, adt_str_size(str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(str));

   // adt_str_push rejects out-of-range byte values
   CuAssertIntEquals(tc, ADT_INVALID_ARGUMENT_ERROR, adt_str_push(str, -1));
   CuAssertIntEquals(tc, ADT_INVALID_ARGUMENT_ERROR, adt_str_push(str, 256));

   // adt_str_length on corrupted UTF-8 bytes returns -1 safely without looping
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_push(str, 0xC3));
   adt_str_setEncoding(str, ADT_STR_ENCODING_UTF8);
   CuAssertIntEquals(tc, -1, adt_str_length(str));

   adt_str_clear(str);
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_push(str, 0xE4));
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_push(str, 'a'));
   adt_str_setEncoding(str, ADT_STR_ENCODING_UTF8);
   CuAssertIntEquals(tc, -1, adt_str_length(str));

   adt_str_delete(str);
}

static void test_adt_str_append_self_and_overflow(CuTest* tc)
{
   adt_str_t *str = adt_str_new_cstr("ab");
   CuAssertPtrNotNull(tc, str);
   CuAssertIntEquals(tc, 16, str->s32Size);

   // Self-append without reallocation (2 -> 4 -> 8 bytes, stays within 16)
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append(str, str));
   CuAssertStrEquals(tc, "abab", adt_str_cstr(str));
   CuAssertIntEquals(tc, 16, str->s32Size);

   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append(str, str));
   CuAssertStrEquals(tc, "abababab", adt_str_cstr(str));
   CuAssertIntEquals(tc, 16, str->s32Size);

   // Self-append forcing reallocation (8 -> 16 -> 32 bytes)
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append(str, str));
   CuAssertIntEquals(tc, 16, adt_str_size(str));
   CuAssertStrEquals(tc, "abababababababab", adt_str_cstr(str));
   CuAssertTrue(tc, str->s32Size > 16);

   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append(str, str));
   CuAssertIntEquals(tc, 32, adt_str_size(str));
   CuAssertStrEquals(tc, "abababababababababababababababab", adt_str_cstr(str));

   // Self-append with UTF-8 forcing growth
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_set_cstr(str, "Malm\xC3\xB6"));
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_append(str, str));
   CuAssertIntEquals(tc, 12, adt_str_size(str));
   CuAssertIntEquals(tc, 10, adt_str_length(str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_getEncoding(str));
   CuAssertStrEquals(tc, "Malm\xC3\xB6Malm\xC3\xB6", adt_str_cstr(str));

   // Self-assignment and empty assignment via adt_str_set
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_set(str, str));
   CuAssertStrEquals(tc, "Malm\xC3\xB6Malm\xC3\xB6", adt_str_cstr(str));
   adt_str_t *empty = adt_str_new();
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_set(str, empty));
   CuAssertIntEquals(tc, 0, adt_str_size(str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(str));

   // Length overflow check in adt_str_append
   adt_str_t *other = adt_str_new_cstr("abc");
   adt_str_set_cstr(str, "x");
   str->s32Cur = INT32_MAX - 2;
   CuAssertIntEquals(tc, ADT_ARRAY_TOO_LARGE_ERROR, adt_str_append(str, other));
   CuAssertIntEquals(tc, INT32_MAX - 2, str->s32Cur);
   str->s32Cur = 1; // Restore valid length before cleanup

   adt_str_delete(other);
   adt_str_delete(empty);
   adt_str_delete(str);
}

static void test_adt_str_push_code_point(CuTest* tc)
{
   adt_str_t *str = adt_str_new();
   CuAssertPtrNotNull(tc, str);

   // NULL self rejected
   CuAssertIntEquals(tc, ADT_INVALID_ARGUMENT_ERROR, adt_str_push_code_point(NULL, 0x41u));

   // Reject surrogates and > U+10FFFF
   CuAssertIntEquals(tc, ADT_INVALID_ARGUMENT_ERROR, adt_str_push_code_point(str, 0xD800u));
   CuAssertIntEquals(tc, ADT_INVALID_ARGUMENT_ERROR, adt_str_push_code_point(str, 0xDFFFu));
   CuAssertIntEquals(tc, ADT_INVALID_ARGUMENT_ERROR, adt_str_push_code_point(str, 0x110000u));
   CuAssertIntEquals(tc, ADT_INVALID_ARGUMENT_ERROR, adt_str_push_code_point(str, 0xFFFFFFFFu));
   CuAssertIntEquals(tc, 0, adt_str_size(str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(str));

   // Boundary 1-byte code points: U+0000 and U+007F preserve ASCII encoding
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_push_code_point(str, 0x0000u));
   CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_push_code_point(str, 0x007Fu));
   CuAssertIntEquals(tc, 2, adt_str_size(str));
   CuAssertIntEquals(tc, 2, adt_str_length(str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(str));
   CuAssertIntEquals(tc, 0x00u, adt_str_data(str)[0]);
   CuAssertIntEquals(tc, 0x7Fu, adt_str_data(str)[1]);
   CuAssertIntEquals(tc, '\0', adt_str_cstr(str)[2]);

   // Boundary multibyte code points: U+0080, U+07FF, U+0800, U+D7FF, U+E000, U+FFFF, U+10000, U+10FFFF
   adt_str_clear(str);
   const uint32_t boundaries[] = {
      0x007Fu,   // 1 byte:  7F
      0x0080u,   // 2 bytes: C2 80
      0x07FFu,   // 2 bytes: DF BF
      0x0800u,   // 3 bytes: E0 A0 80
      0xD7FFu,   // 3 bytes: ED 9F BF
      0xE000u,   // 3 bytes: EE 80 80
      0xFFFFu,   // 3 bytes: EF BF BF
      0x10000u,  // 4 bytes: F0 90 80 80
      0x10FFFFu  // 4 bytes: F4 8F BF BF
   };
   const uint8_t expected_bytes[] = {
      0x7Fu,
      0xC2u, 0x80u,
      0xDFu, 0xBFu,
      0xE0u, 0xA0u, 0x80u,
      0xEDu, 0x9Fu, 0xBFu,
      0xEEu, 0x80u, 0x80u,
      0xEFu, 0xBFu, 0xBFu,
      0xF0u, 0x90u, 0x80u, 0x80u,
      0xF4u, 0x8Fu, 0xBFu, 0xBFu
   };

   for (size_t i = 0u; i < (sizeof(boundaries) / sizeof(boundaries[0])); i++)
   {
      CuAssertIntEquals(tc, ADT_NO_ERROR, adt_str_push_code_point(str, boundaries[i]));
      if (i == 0u)
      {
         CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(str));
      }
      else
      {
         CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_getEncoding(str));
      }
   }

   CuAssertIntEquals(tc, (int) sizeof(expected_bytes), adt_str_size(str));
   CuAssertIntEquals(tc, (int) (sizeof(boundaries) / sizeof(boundaries[0])), adt_str_length(str));
   CuAssertIntEquals(tc, 0, memcmp(adt_str_data(str), expected_bytes, sizeof(expected_bytes)));
   CuAssertIntEquals(tc, 0, memcmp(adt_str_cstr(str), expected_bytes, sizeof(expected_bytes)));
   CuAssertIntEquals(tc, '\0', adt_str_cstr(str)[sizeof(expected_bytes)]);

   // Allocation failure is atomic: original ASCII string and encoding remain unchanged
   adt_str_t *oom_str = adt_str_new_cstr("0123456789abcde"); // 15 bytes (fills 16-byte slab)
   CuAssertPtrNotNull(tc, oom_str);
   CuAssertIntEquals(tc, 16, oom_str->s32Size);
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(oom_str));
   adt_str_test_fail_next_alloc(true);
   CuAssertIntEquals(tc, ADT_MEM_ERROR, adt_str_push_code_point(oom_str, 0x1F600u));
   CuAssertIntEquals(tc, 15, adt_str_size(oom_str));
   CuAssertIntEquals(tc, 15, adt_str_length(oom_str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_getEncoding(oom_str));
   CuAssertStrEquals(tc, "0123456789abcde", adt_str_cstr(oom_str));

   // Overflow failure is atomic
   oom_str->s32Cur = INT32_MAX - 3;
   CuAssertIntEquals(tc, ADT_ARRAY_TOO_LARGE_ERROR, adt_str_push_code_point(oom_str, 0x1F600u));
   CuAssertIntEquals(tc, INT32_MAX - 3, oom_str->s32Cur);
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_get_encoding(oom_str));
   oom_str->s32Cur = 15; // Restore valid length before cleanup

   // Verify snake_case canonical APIs alongside legacy camelCase macros
   CuAssertIntEquals(tc, '0', adt_str_char_at(oom_str, 0));
   CuAssertIntEquals(tc, '0', adt_str_charAt(oom_str, 0));
   adt_str_set_encoding(oom_str, ADT_STR_ENCODING_UTF8);
   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_get_encoding(oom_str));
   CuAssertIntEquals(tc, ADT_STR_ENCODING_UTF8, adt_str_getEncoding(oom_str));
   adt_str_setEncoding(oom_str, ADT_STR_ENCODING_ASCII);
   CuAssertIntEquals(tc, ADT_STR_ENCODING_ASCII, adt_str_get_encoding(oom_str));

   adt_str_delete(oom_str);
   adt_str_delete(str);
}

