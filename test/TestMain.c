/*****************************************************************************
 * \file      TestMain.c
 * \author    Conny Gustafsson
 * \date      2013-08-06
 * \brief     Unit test runner main
 *
 * Copyright (c) 2013-2026 Conny Gustafsson
 * SPDX-License-Identifier: MIT
 * See LICENSE in project root for full license terms.
 ******************************************************************************/
#include "test_common.h"
#include <stdio.h>

void vfree(void *p) { free(p); }

CuSuite *testsuite_adt_str(void);
CuSuite *testsuite_adt_ary(void);
CuSuite *testsuite_adt_hash(void);
CuSuite *testsuite_adt_stack(void);
CuSuite *testsuite_adt_u16Map(void);
CuSuite *testsuite_adt_list(void);
CuSuite *testsuite_adt_u32List(void);
CuSuite *testsuite_adt_bytearray(void);
CuSuite *testsuite_adt_priorityHeap(void);
CuSuite *testsuite_adt_u32Set(void);
CuSuite *testsuite_adt_ringbuf(void);
CuSuite *testsuite_adt_streambuffer(void);
CuSuite *testsuite_adt_bytes(void);
CuSuite *testsuite_adt_error(void);
CuSuite *testsuite_adt_partition(void);
CuSuite *testsuite_adt_range_list(void);
CuSuite *testsuite_adt_utf8(void);

void RunAllTests(void)
{
  CuString *output = CuStringNew();
  CuSuite *suite = CuSuiteNew();

  CuSuiteAddSuite(suite, testsuite_adt_str());
  CuSuiteAddSuite(suite, testsuite_adt_ary());
  CuSuiteAddSuite(suite, testsuite_adt_hash());
  CuSuiteAddSuite(suite, testsuite_adt_stack());
  CuSuiteAddSuite(suite, testsuite_adt_u16Map());
  CuSuiteAddSuite(suite, testsuite_adt_list());
  CuSuiteAddSuite(suite, testsuite_adt_u32List());
  CuSuiteAddSuite(suite, testsuite_adt_bytearray());
  CuSuiteAddSuite(suite, testsuite_adt_priorityHeap());
  CuSuiteAddSuite(suite, testsuite_adt_u32Set());
  CuSuiteAddSuite(suite, testsuite_adt_ringbuf());
  CuSuiteAddSuite(suite, testsuite_adt_streambuffer());
  CuSuiteAddSuite(suite, testsuite_adt_bytes());
  CuSuiteAddSuite(suite, testsuite_adt_error());
  CuSuiteAddSuite(suite, testsuite_adt_partition());
  CuSuiteAddSuite(suite, testsuite_adt_range_list());
  CuSuiteAddSuite(suite, testsuite_adt_utf8());


  CuSuiteRun(suite);
  CuSuiteSummary(suite, output);
  CuSuiteDetails(suite, output);
  printf("%s\n", output->buffer);
  CuSuiteDelete(suite);
  CuStringDelete(output);
}

int main(void)
{
  RunAllTests();
  return 0;
}
