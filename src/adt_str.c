/*****************************************************************************
* \file      adt_str.c
* \author    Conny Gustafsson
* \date      2013-05-09
* \brief     String Container
*
* Copyright (c) 2013-2026 Conny Gustafsson
* SPDX-License-Identifier: MIT
* See LICENSE in project root for full license terms.
******************************************************************************/
//////////////////////////////////////////////////////////////////////////////
// INCLUDES
//////////////////////////////////////////////////////////////////////////////
#include "adt_str.h"
#include "adt_bytes.h"
#include <string.h>
#include <limits.h>
#include <malloc.h>
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#ifdef MEM_LEAK_CHECK
#include "CMemLeak.h"
#endif

//////////////////////////////////////////////////////////////////////////////
// PRIVATE CONSTANTS AND DATA TYPES
//////////////////////////////////////////////////////////////////////////////

/*
 * Each string starts out being 16 bytes in length
 * When self becomes too small, it quadruples in size (multiply by 4) until it reaches 64K.
 * It then doubles until it reaches 64MB. After that it does linear growth in chunks of 64MB.
 */
#define MIN_BLOCK_SIZE     16
#define MEDIUM_BLOCK_SIZE  65536
#define LARGE_BLOCK_SIZE   67108864

#ifdef UNIT_TEST
# define DYN_STATIC
#else
# define DYN_STATIC static
#endif

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTION PROTOTYPES
//////////////////////////////////////////////////////////////////////////////
static int32_t adt_str_calcSize(int32_t s32CurSize, int32_t s32NewSize);
DYN_STATIC adt_str_encoding_t adt_utf8_checkEncodingAndSize(const uint8_t *strBuf, int32_t maxBufLen, int32_t *strLen);
DYN_STATIC int32_t adt_utf8_readCodePoint(const uint8_t *strBuf, int32_t bufLen, int *codePoint);
static int adt_str_lt_ascii(const adt_str_t *self, const adt_str_t *other);
static int adt_str_lt_utf8(const adt_str_t *self, const adt_str_t *other);


//////////////////////////////////////////////////////////////////////////////
// PRIVATE VARIABLES
//////////////////////////////////////////////////////////////////////////////
#ifdef UNIT_TEST
static bool m_fail_next_alloc = false;

void adt_str_test_fail_next_alloc(bool enable)
{
   m_fail_next_alloc = enable;
}
#endif

//////////////////////////////////////////////////////////////////////////////
// PUBLIC FUNCTIONS
//////////////////////////////////////////////////////////////////////////////

/* constructors */

void adt_str_create(adt_str_t *self)
{
   if(self)
   {
      self->s32Cur = 0;
      self->s32Size = 0;
      self->pAlloc = NULL;
      self->last_error = ADT_NO_ERROR;
      self->encoding = ADT_STR_ENCODING_ASCII;
   }
}

adt_str_t *adt_str_new(void)
{
   adt_str_t *self;
   if((self = (adt_str_t*) malloc(sizeof(adt_str_t))) == NULL){
      return NULL;
   }
   adt_str_create(self);
   return self;
}

/**
 * Creates a copy of another ADT string
 */
adt_str_t *adt_str_clone(const adt_str_t* other)
{
   adt_str_t *self = NULL;
   if (other != NULL)
   {
      self = adt_str_new();
      if (self != NULL)
      {
         adt_error_t result = adt_str_set(self, other);
         if (result != ADT_NO_ERROR)
         {
            adt_str_delete(self);
            self = NULL;
         }
      }
   }
   return self;
}

/**
 * Creates a new string based on a bounded string (bstr)
 * alias: adt_str_make
 */
adt_str_t *adt_str_new_bstr(const uint8_t *pBegin, const uint8_t *pEnd)
{
   adt_str_t *self = NULL;
   if( (pBegin != NULL) && (pEnd != NULL) && (pEnd >= pBegin) )
   {
      self = adt_str_new();
      if (self != NULL)
      {
         adt_error_t result = adt_str_set_bstr(self, pBegin, pEnd);
         if (result != ADT_NO_ERROR)
         {
            adt_str_delete(self);
            self = NULL;
         }
      }
   }
   return self;
}

adt_str_t *adt_str_new_cstr(const char * other)
{
   adt_str_t *self = NULL;
   if( other != NULL )
   {
      self = adt_str_new();
      if (self != NULL)
      {
         adt_error_t result = adt_str_set_cstr(self, other);
         if (result != ADT_NO_ERROR)
         {
            adt_str_delete(self);
            self = NULL;
         }
      }
   }
   return self;
}

adt_str_t *adt_str_new_bytearray(adt_bytearray_t *bytearray)
{
   if (bytearray != NULL)
   {
      adt_str_t *self = NULL;
      const uint8_t *pBegin, *pEnd;
      pBegin = adt_bytearray_data(bytearray);
      pEnd = pBegin + adt_bytearray_length(bytearray);
      if( (pBegin != NULL) && (pEnd != NULL) && (pEnd >= pBegin) )
      {
         self = adt_str_new();
         if (self != NULL)
         {
            adt_error_t result = adt_str_set_bstr(self, pBegin, pEnd);
            if (result != ADT_NO_ERROR)
            {
               adt_str_delete(self);
               self = NULL;
            }
         }
      }
      return self;
   }
   return NULL;
}

/**
 * Creates a new string by concatenating two existing strings together.
 * This function does not mutate existing strings.
 */
adt_str_t *adt_str_concat(const adt_str_t *lhs, const adt_str_t *rhs)
{
   //NOT YET IMPLEMENTED
   (void) lhs;
   (void) rhs;
   return NULL;
}

adt_str_t *adt_str_new_utf8(void)
{
   adt_str_t *self = adt_str_new();
   if (self != NULL)
   {
      adt_str_set_encoding(self, ADT_STR_ENCODING_UTF8);
   }
   return self;
}

/* destructors */

void adt_str_destroy(adt_str_t *self)
{
   if(self != NULL)
   {
      if(self->pAlloc != NULL)
      {
         free(self->pAlloc);
         self->pAlloc = NULL;
      }
      self->s32Size = 0;
      adt_str_clear(self);
   }
}

void adt_str_delete(adt_str_t *self)
{
   if(self != NULL)
   {
      adt_str_destroy(self);
      free(self);
   }
}

void adt_str_vdelete(void *arg)
{
   adt_str_delete((adt_str_t*) arg);
}

/**** string manipulation ****/


/**
 * Overwrites this string with data from another string
 */
adt_error_t adt_str_set(adt_str_t *self, const adt_str_t* other)
{
   adt_error_t retval = ADT_NO_ERROR;

   if( (self == NULL) || (other == NULL) )
   {
      retval = ADT_INVALID_ARGUMENT_ERROR;
   }
   else if (self != other)
   {
      int32_t s32Size = other->s32Cur;
      if (s32Size == 0)
      {
         adt_str_clear(self);
      }
      else
      {
         if (other->pAlloc == NULL)
         {
            return ADT_INVALID_ARGUMENT_ERROR;
         }
         adt_error_t result = adt_str_reserve(self, s32Size);
         if (result == ADT_NO_ERROR)
         {
            assert(self->pAlloc != NULL);
            assert(self->s32Size > s32Size);
            memcpy(self->pAlloc, other->pAlloc, (size_t) s32Size);
            self->s32Cur = s32Size;
            self->encoding = other->encoding;
            self->last_error = ADT_NO_ERROR;
         }
         else
         {
            retval = result;
         }
      }
   }
   return retval;
}

/**
 * Overwrites this string with data from a bounded string (bstr)
 */
adt_error_t adt_str_set_bstr(adt_str_t *self, const uint8_t *pBegin, const uint8_t *pEnd)
{
   adt_error_t retval = ADT_NO_ERROR;

   if( (self == NULL) || (pBegin == NULL) || (pEnd == NULL) || (pEnd < pBegin) )
   {
      retval = ADT_INVALID_ARGUMENT_ERROR;
   }
   else
   {
      ptrdiff_t diff = pEnd - pBegin;
      if (diff > (ptrdiff_t) (INT32_MAX - 1))
      {
         return ADT_ARRAY_TOO_LARGE_ERROR;
      }
      int32_t bufLen = (int32_t) diff;
      if (bufLen == 0)
      {
         adt_str_clear(self);
      }
      else
      {
         int32_t strSize = 0;
         adt_str_encoding_t encoding = adt_utf8_checkEncodingAndSize(pBegin, bufLen, &strSize);
         if ( (encoding != ADT_STR_ENCODING_ASCII) && (encoding != ADT_STR_ENCODING_UTF8) )
         {
            retval = ADT_UNKNOWN_ENCODING_ERROR;
         }
         else if (strSize == 0)
         {
            adt_str_clear(self);
         }
         else
         {
            adt_error_t result = adt_str_reserve(self, strSize);
            if (result == ADT_NO_ERROR)
            {
               assert(self->pAlloc != NULL);
               assert(self->s32Size > strSize);
               memcpy(self->pAlloc, pBegin, (size_t) strSize);
               self->s32Cur = strSize;
               self->encoding = encoding;
               self->last_error = ADT_NO_ERROR;
            }
            else
            {
               retval = result;
            }
         }
      }
   }
   return retval;
}

/**
 * Overwrites this string with data from a C string (cstr)
 */
adt_error_t adt_str_set_cstr(adt_str_t *self, const char *cstr)
{
   adt_error_t retval = ADT_NO_ERROR;
   if( (self == NULL) || (cstr == NULL) )
   {
      retval = ADT_INVALID_ARGUMENT_ERROR;
   }
   else
   {
      int32_t s32Size = 0;
      adt_str_encoding_t encoding = adt_utf8_checkEncodingAndSize((const uint8_t*) cstr, 0, &s32Size);
      if ( (encoding != ADT_STR_ENCODING_ASCII) && (encoding != ADT_STR_ENCODING_UTF8) )
      {
         retval = ADT_UNKNOWN_ENCODING_ERROR;
      }
      else if (s32Size == 0)
      {
         adt_str_clear(self);
      }
      else
      {
         adt_error_t result = adt_str_reserve(self, s32Size);
         if (result == ADT_NO_ERROR)
         {
            assert(self->pAlloc != NULL);
            assert(self->s32Size > s32Size);
            memcpy(self->pAlloc, cstr, (size_t) s32Size);
            self->s32Cur = s32Size;
            self->encoding = encoding;
            self->last_error = ADT_NO_ERROR;
         }
         else
         {
            retval = result;
         }
      }
   }
   return retval;
}

/**
 * Appends another string after this string
 */
adt_error_t adt_str_append(adt_str_t *self, const adt_str_t* other)
{
   adt_error_t retval = ADT_NO_ERROR;
   if ( (self == NULL) || (other == NULL) )
   {
      retval = ADT_INVALID_ARGUMENT_ERROR;
   }
   else
   {
      if (other->s32Cur > 0)
      {
         if (other->pAlloc == NULL)
         {
            return ADT_INVALID_ARGUMENT_ERROR;
         }
         if (other->s32Cur > (INT32_MAX - 1 - self->s32Cur))
         {
            return ADT_ARRAY_TOO_LARGE_ERROR;
         }
         const int32_t appendLen = other->s32Cur;
         const adt_str_encoding_t otherEncoding = other->encoding;
         const int32_t newLen = self->s32Cur + appendLen;
         const adt_error_t result = adt_str_reserve(self, newLen);
         if (result == ADT_NO_ERROR)
         {
            const uint8_t *src = (self == other) ? self->pAlloc : other->pAlloc;
            assert(self->s32Cur >= 0);
            assert(self->s32Cur < self->s32Size);
            assert(appendLen <= self->s32Size - self->s32Cur - 1);
            assert(self->pAlloc != NULL);
            assert(src != NULL);
            memcpy(self->pAlloc + self->s32Cur, src, (size_t) appendLen);
            self->s32Cur = newLen;
            if ( (self->encoding == ADT_STR_ENCODING_ASCII) && (otherEncoding == ADT_STR_ENCODING_UTF8) )
            {
               self->encoding = otherEncoding;
            }
            self->last_error = ADT_NO_ERROR;
         }
         else
         {
            retval = result;
         }
      }
   }
   return retval;
}

/**
 * Appends data from a bounded string after this string
 */
adt_error_t adt_str_append_bstr(adt_str_t *self, const uint8_t *pBegin, const uint8_t *pEnd)
{
   adt_error_t retval = ADT_NO_ERROR;
   if( (self == NULL) || (pBegin == NULL) || (pEnd == NULL) || (pEnd < pBegin) )
   {
      retval = ADT_INVALID_ARGUMENT_ERROR;
   }
   else
   {
      ptrdiff_t diff = pEnd - pBegin;
      if (diff > (ptrdiff_t) (INT32_MAX - 1))
      {
         return ADT_ARRAY_TOO_LARGE_ERROR;
      }
      int32_t bufLen = (int32_t) diff;
      if (bufLen > 0)
      {
         int32_t strSize = 0;
         adt_str_encoding_t encoding = adt_utf8_checkEncodingAndSize(pBegin, bufLen, &strSize);
         if ( (encoding != ADT_STR_ENCODING_ASCII) && (encoding != ADT_STR_ENCODING_UTF8) )
         {
            retval = ADT_UNKNOWN_ENCODING_ERROR;
         }
         else if (strSize > 0)
         {
            if (strSize > (INT32_MAX - 1 - self->s32Cur))
            {
               return ADT_ARRAY_TOO_LARGE_ERROR;
            }
            const int32_t newLen = self->s32Cur + strSize;
            const adt_error_t result = adt_str_reserve(self, newLen);
            if (result == ADT_NO_ERROR)
            {
               assert(self->pAlloc != NULL);
               assert(self->s32Cur >= 0);
               assert(self->s32Cur < self->s32Size);
               assert(strSize <= self->s32Size - self->s32Cur - 1);
               memcpy(self->pAlloc + self->s32Cur, pBegin, (size_t) strSize);
               self->s32Cur = newLen;
               if ( (self->encoding == ADT_STR_ENCODING_ASCII) && (encoding == ADT_STR_ENCODING_UTF8) )
               {
                  self->encoding = encoding;
               }
               self->last_error = ADT_NO_ERROR;
            }
            else
            {
               retval = result;
            }
         }
      }
   }
   return retval;
}

/**
 * Appends data from a C string after this string
 */
adt_error_t adt_str_append_cstr(adt_str_t *self, const char *cstr)
{
   adt_error_t retval = ADT_NO_ERROR;
   if ( (self == NULL) || (cstr == NULL) )
   {
      retval = ADT_INVALID_ARGUMENT_ERROR;
   }
   else
   {
      int32_t s32Size = 0;
      adt_str_encoding_t encoding = adt_utf8_checkEncodingAndSize((const uint8_t*) cstr, 0, &s32Size);
      if ( (encoding != ADT_STR_ENCODING_ASCII) && (encoding != ADT_STR_ENCODING_UTF8) )
      {
         retval = ADT_UNKNOWN_ENCODING_ERROR;
      }
      else if (s32Size > 0)
      {
         if (s32Size > (INT32_MAX - 1 - self->s32Cur))
         {
            return ADT_ARRAY_TOO_LARGE_ERROR;
         }
         const int32_t newSize = self->s32Cur + s32Size;
         const adt_error_t result = adt_str_reserve(self, newSize);
         if (result == ADT_NO_ERROR)
         {
            assert(self->s32Cur >= 0);
            assert(self->s32Cur < self->s32Size);
            assert(s32Size <= self->s32Size - self->s32Cur - 1);
            memcpy(self->pAlloc + self->s32Cur, cstr, (size_t) s32Size);
            self->s32Cur = newSize;
            if ( (self->encoding == ADT_STR_ENCODING_ASCII) && (encoding == ADT_STR_ENCODING_UTF8) )
            {
               self->encoding = encoding;
            }
            self->last_error = ADT_NO_ERROR;
         }
         else
         {
            retval = result;
         }
      }
   }
   return retval;
}

void adt_str_prepend(adt_str_t *self, const adt_str_t* other);
void adt_str_prepend_bstr(adt_str_t *self, const uint8_t *pBegin, const uint8_t *pEnd);
void adt_str_prepend_cstr(adt_str_t *self, const char *cstr);

adt_error_t adt_str_push(adt_str_t *self, const int c)
{
   adt_error_t retval = ADT_NO_ERROR;
   if( (self == NULL) || (c < 0) || (c > 255) )
   {
      retval = ADT_INVALID_ARGUMENT_ERROR;
   }
   else
   {
      if (self->s32Cur > INT32_MAX - 2)
      {
         retval = ADT_ARRAY_TOO_LARGE_ERROR;
      }
      else
      {
         adt_error_t result = adt_str_reserve(self, self->s32Cur + 1);
         if (result == ADT_NO_ERROR)
         {
            assert(self->pAlloc != NULL);
            assert(self->s32Cur >= 0);
            assert(self->s32Cur + 1 < self->s32Size);
            self->pAlloc[self->s32Cur++] = (uint8_t) c;
            self->last_error = ADT_NO_ERROR;
         }
         else
         {
            retval = result;
         }
      }
   }
   return retval;
}

adt_error_t adt_str_push_code_point(adt_str_t *self, uint32_t code_point)
{
   uint8_t encoded[4];
   int32_t encoded_len = 0;

   if (self == NULL)
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   if (((code_point >= 0xD800u) && (code_point <= 0xDFFFu)) || (code_point > 0x10FFFFu))
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }

   if (code_point <= 0x7Fu)
   {
      encoded[0] = (uint8_t) code_point;
      encoded_len = 1;
   }
   else if (code_point <= 0x7FFu)
   {
      encoded[0] = (uint8_t) (0xC0u | (code_point >> 6u));
      encoded[1] = (uint8_t) (0x80u | (code_point & 0x3Fu));
      encoded_len = 2;
   }
   else if (code_point <= 0xFFFFu)
   {
      encoded[0] = (uint8_t) (0xE0u | (code_point >> 12u));
      encoded[1] = (uint8_t) (0x80u | ((code_point >> 6u) & 0x3Fu));
      encoded[2] = (uint8_t) (0x80u | (code_point & 0x3Fu));
      encoded_len = 3;
   }
   else
   {
      encoded[0] = (uint8_t) (0xF0u | (code_point >> 18u));
      encoded[1] = (uint8_t) (0x80u | ((code_point >> 12u) & 0x3Fu));
      encoded[2] = (uint8_t) (0x80u | ((code_point >> 6u) & 0x3Fu));
      encoded[3] = (uint8_t) (0x80u | (code_point & 0x3Fu));
      encoded_len = 4;
   }

   if (encoded_len > (INT32_MAX - 1 - self->s32Cur))
   {
      return ADT_ARRAY_TOO_LARGE_ERROR;
   }

   {
      const int32_t new_len = self->s32Cur + encoded_len;
      const adt_error_t result = adt_str_reserve(self, new_len);
      if (result != ADT_NO_ERROR)
      {
         return result;
      }
      assert(self->pAlloc != NULL);
      assert(self->s32Cur >= 0);
      assert(new_len < self->s32Size);
      memcpy(self->pAlloc + self->s32Cur, encoded, (size_t) encoded_len);
      self->s32Cur = new_len;
      if ((encoded_len > 1) && (self->encoding == ADT_STR_ENCODING_ASCII))
      {
         self->encoding = ADT_STR_ENCODING_UTF8;
      }
      self->last_error = ADT_NO_ERROR;
   }
   return ADT_NO_ERROR;
}

int adt_str_pop(adt_str_t *self)
{
   int retval = -1;
   if(self != NULL)
   {
      if(self->s32Cur>0)
      {
         retval = (int) self->pAlloc[--self->s32Cur];
         self->last_error = ADT_NO_ERROR;
      }
      else
      {
         self->last_error = ADT_UNDERFLOW_ERROR;
      }
   }
   return retval;
}

/* getters */

int adt_str_char_at(adt_str_t *self, const int index)
{
   int retval = -1;
   adt_error_t errorCode = ADT_NO_ERROR;
   if(self != NULL)
   {
      int32_t s32Index;
      if(index < 0)
      {
         s32Index=(int32_t) (-index);
         if(s32Index <= self->s32Cur)
         {
            s32Index = self->s32Cur-s32Index;
         }
         else
         {
            errorCode = ADT_INDEX_OUT_OF_BOUNDS_ERROR;
         }
      }
      else
      {
         s32Index = (int32_t) index;
         if(s32Index >= self->s32Cur)
         {
            errorCode = ADT_INDEX_OUT_OF_BOUNDS_ERROR;
         }
      }
      if (errorCode == ADT_NO_ERROR)
      {
         retval = (int) self->pAlloc[s32Index];
         self->last_error = ADT_NO_ERROR;
      }
      else
      {
         self->last_error = errorCode;
      }
   }
   return retval;

}

const char* adt_str_cstr(adt_str_t *self)
{
   const char *retval = NULL;
   if(self != NULL)
   {
      adt_error_t result = ADT_NO_ERROR;
      if(self->pAlloc == NULL)
      {
         result = adt_str_reserve(self, 0);
      }
      if ((result == ADT_NO_ERROR) && (self->pAlloc != NULL))
      {
         assert(self->s32Cur >= 0);
         assert(self->s32Cur < self->s32Size);
         self->pAlloc[self->s32Cur] = 0u;
         retval = (const char*) self->pAlloc;
         self->last_error = ADT_NO_ERROR;
      }
      else if (result != ADT_NO_ERROR)
      {
         self->last_error = result;
      }
      else
      {
         self->last_error = ADT_MEM_ERROR;
      }
   }
   return retval;
}

adt_error_t adt_str_bstr(adt_str_t *self, const char **ppBegin, const char **ppEnd)
{
   (void) self;
   (void) ppBegin;
   (void) ppEnd;
   return ADT_NOT_IMPLEMENTED_ERROR;
}

adt_bytearray_t *adt_str_bytearray(adt_str_t *self)
{
   adt_bytearray_t *retval = NULL;
   if (self != NULL)
   {
      retval = adt_bytearray_new();
      if (retval != NULL)
      {
         adt_error_t result;
         uint32_t u32Size = (uint32_t) self->s32Cur;
         result = adt_bytearray_resize(retval, u32Size);
         if (result == ADT_NO_ERROR)
         {
            assert(adt_bytearray_length(retval) == u32Size);
            memcpy(adt_bytearray_data(retval), self->pAlloc, (size_t) self->s32Cur);
         }
         else
         {
            adt_bytearray_delete(retval);
            retval = NULL;
         }
      }
   }
   return retval;
}

struct adt_bytes_tag *adt_str_bytes(adt_str_t *self)
{
   adt_bytes_t *retval = NULL;
   if (self != NULL)
   {
      retval = adt_bytes_new(self->pAlloc, (uint32_t) self->s32Cur);
   }
   return retval;
}

uint8_t* adt_str_data(adt_str_t const* self)
{
   if (self != NULL)
   {
      return self->pAlloc;
   }
   return 0;
}

/* utility */

void adt_str_set_encoding(adt_str_t *self, const adt_str_encoding_t new_encoding)
{
   if ( (self != NULL) && ( (new_encoding == ADT_STR_ENCODING_ASCII) || (new_encoding == ADT_STR_ENCODING_UTF8) ))
   {
      self->encoding = new_encoding;
   }
}

adt_str_encoding_t adt_str_get_encoding(const adt_str_t *self)
{
   if (self != NULL)
   {
      return self->encoding;
   }
   return ADT_STR_ENCODING_UNKNOWN;
}

bool adt_str_is_empty(const adt_str_t* self)
{
   if (self != NULL)
   {
      return self->s32Cur > 0? false : true;
   }
   return false;
}

int32_t adt_str_length(const adt_str_t *self)
{
   int32_t retval = -1;
   if (self != NULL)
   {
      if (self->encoding == ADT_STR_ENCODING_ASCII)
      {
         retval = self->s32Cur;
      }
      else if (self->encoding == ADT_STR_ENCODING_UTF8)
      {
         const uint8_t *p = self->pAlloc;
         int32_t remain = self->s32Cur;
         retval = 0;
         while(remain > 0)
         {
            int codePoint;
            int32_t size = adt_utf8_readCodePoint(p, remain, &codePoint);
            if (size <= 0)
            {
               retval = -1;
               break;
            }
            retval++;
            remain -= size;
            p += size;
         }
      }
      else
      {
         //not implemented
      }
   }
   return retval;
}

int32_t adt_str_size(const adt_str_t *self)
{
   if (self != NULL)
   {
      return self->s32Cur;
   }
   return -1;
}

/**
 * Reserves memory for a larger string without actually changing string contents.
 */
adt_error_t adt_str_reserve(adt_str_t *self, int32_t s32NewLen)
{
   adt_error_t retval = ADT_NO_ERROR;

   if ( (self == NULL) || (s32NewLen < 0) )
   {
      retval = ADT_INVALID_ARGUMENT_ERROR;
   }
   else if (s32NewLen > (INT32_MAX - 1))
   {
      retval = ADT_ARRAY_TOO_LARGE_ERROR;
   }
   else
   {
      s32NewLen++; //reserve 1 byte for null terminator
      if (self->s32Size < s32NewLen)
      {
         uint8_t *pStr;
         int32_t s32Size;

         s32Size = adt_str_calcSize(self->s32Size, s32NewLen);
#ifdef UNIT_TEST
         if (m_fail_next_alloc)
         {
            m_fail_next_alloc = false;
            pStr = NULL;
         }
         else
         {
            pStr = (uint8_t*) malloc((size_t) s32Size);
         }
#else
         pStr = (uint8_t*) malloc((size_t) s32Size);
#endif
         if (pStr == NULL)
         {
            retval = ADT_MEM_ERROR;
         }
         else
         {
            if(self->pAlloc != NULL)
            {
               assert(self->s32Cur >= 0);
               assert(self->s32Cur < self->s32Size);
               assert(self->s32Cur < s32Size);
               memcpy(pStr, self->pAlloc, (size_t) self->s32Cur);
               free(self->pAlloc);
            }
            self->pAlloc = pStr;
            self->s32Size = s32Size;
         }
      }
   }
   return retval;
}

/**
 * Clears string but keeps allocated memory
 */
void adt_str_clear(adt_str_t *self)
{

   if (self != NULL)
   {
      self->s32Cur = 0;
      self->last_error = ADT_NO_ERROR;
      self->encoding = ADT_STR_ENCODING_ASCII;
   }
}

adt_error_t adt_str_get_last_error(const adt_str_t *self)
{
   if (self != NULL)
   {
      return self->last_error;
   }
   return ADT_INVALID_ARGUMENT_ERROR;
}

bool adt_str_equal(const adt_str_t *self, const adt_str_t* other);
bool adt_str_equal_bstr(const adt_str_t *self, const char *pBegin, const char *pEnd);
bool adt_str_equal_cstr(const adt_str_t *self, const char *cstr)
{
   if ( (self != NULL) && (cstr != NULL))
   {
      if ( (*cstr == '\0') && (self->s32Cur == 0) )
      {
         return true;
      }
      else if (self->s32Cur > 0 && self->pAlloc != NULL)
      {
         const uint8_t *pStr = (const uint8_t*) cstr;
         const uint8_t *pNext = self->pAlloc;
         const uint8_t *pEnd = self->pAlloc + self->s32Cur;
         while(pNext < pEnd)
         {
            uint8_t c = *pNext;
            uint8_t d = *pStr;
            if ( (c != d) || (d == 0) )
            {
               break;
            }
            ++pNext;
            ++pStr;
         }
         if ( (*pStr == '\0') && (pNext == pEnd) )
         {
            return true;
         }
      }
   }
   return false;
}

/*
 * Returns 1 if left string is lexicographically less than than right string.
 * Returns 0 otherwise.
 * Retuns -1 in error.
 */
int adt_str_lt(const adt_str_t *self, const adt_str_t *other)
{
   if ( (self != NULL) && (other != NULL) )
   {
      if ( (self->encoding == ADT_STR_ENCODING_ASCII) && (other->encoding == ADT_STR_ENCODING_ASCII) )
      {
         return adt_str_lt_ascii(self, other);
      }
      else if ( ((self->encoding == ADT_STR_ENCODING_ASCII) || (self->encoding == ADT_STR_ENCODING_UTF8)) &&
                ((other->encoding == ADT_STR_ENCODING_ASCII) || (other->encoding == ADT_STR_ENCODING_UTF8)) )
      {
         return adt_str_lt_utf8(self, other);
      }
   }
   return -1;
}


int adt_str_vlt(const void *a, const void *b)
{
   return adt_str_lt ((const adt_str_t*) a, (const adt_str_t*) b);
}

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTIONS
//////////////////////////////////////////////////////////////////////////////

/**
 * Calculates the amount of memory to allocate for a string.
 *
 * Each string starts out being 16 bytes in length
 * When that becomes too small, it quadruples in size (multiply by 4) until it reaches 64K.
 * It then doubles until it reaches 64MB. After that it does linear growth in chunks of 64MB.
 */

static int32_t adt_str_calcSize(int32_t s32CurSize, int32_t s32NewSize)
{

   if(s32CurSize>=s32NewSize)
   {
      return s32CurSize;
   }

   if(s32NewSize > (INT_MAX - LARGE_BLOCK_SIZE) )
   {
      return INT_MAX;
   }
   else if( s32NewSize>=LARGE_BLOCK_SIZE )
   {
      //upgrade s32CurLen to LARGE_BLOCK_SIZE
      if( s32CurSize < LARGE_BLOCK_SIZE )
      {
         s32CurSize = LARGE_BLOCK_SIZE;
      }
      while(s32CurSize<s32NewSize) s32CurSize+=LARGE_BLOCK_SIZE;
   }
   else if(s32NewSize >= MEDIUM_BLOCK_SIZE)
   {
      //upgrade s32CurLen to MEDIUM_BLOCK_SIZE
      if( s32CurSize < MEDIUM_BLOCK_SIZE )
      {
         s32CurSize = MEDIUM_BLOCK_SIZE;
      }
      while(s32CurSize<s32NewSize) s32CurSize*=2;
   }
   else
   {
      //upgrade s32CurLen to MIN_BLOCK_SIZE
      if( s32CurSize < MIN_BLOCK_SIZE )
      {
         s32CurSize = MIN_BLOCK_SIZE;
      }
      while(s32CurSize<s32NewSize) s32CurSize*=4;
   }
   return s32CurSize;
}

/**
 * Returns both encoding and size of the string.
 * If parameter maxBufLen is 0 the function will stop on first occurence of a NULL character.
 * If maxBufLen is greater than zero the function will stop on first occurnce of a NULL character or when string size equals to maxBufLen
 */
DYN_STATIC adt_str_encoding_t adt_utf8_checkEncodingAndSize(const uint8_t *strBuf, int32_t maxBufLen, int32_t *strSize)
{
   if ( (strBuf == NULL) || (maxBufLen < 0) || (strSize == NULL) )
   {
      return ADT_STR_ENCODING_UNKNOWN;
   }
   const uint8_t *p = strBuf;
   adt_str_encoding_t retval = ADT_STR_ENCODING_ASCII;
   int32_t size = 0;
   while( (maxBufLen == 0) || (size < maxBufLen) )
   {
      const uint8_t c = *p;
      if (c == 0u)
      {
         break;
      }
      if (c < 0x80u)
      {
         p++;
         size++;
      }
      else
      {
         int32_t avail = 0;
         int codePoint = 0;
         int32_t seqLen = 0;
         if (maxBufLen == 0)
         {
            while ( (avail < 4) && (p[avail] != 0u) )
            {
               avail++;
            }
         }
         else
         {
            avail = maxBufLen - size;
         }
         seqLen = adt_utf8_readCodePoint(p, avail, &codePoint);
         if (seqLen <= 0)
         {
            *strSize = 0;
            return ADT_STR_ENCODING_UNKNOWN;
         }
         retval = ADT_STR_ENCODING_UTF8;
         p += seqLen;
         size += seqLen;
      }
   }
   *strSize = size;
   return retval;
}

DYN_STATIC int32_t adt_utf8_readCodePoint(const uint8_t *strBuf, int32_t bufLen, int *codePoint)
{
   if ( (strBuf == NULL) || (bufLen < 0) || (codePoint == NULL) )
   {
      return ADT_UTF8_INVALID_ARGUMENT;
   }
   if (bufLen == 0)
   {
      return 0;
   }

   const uint8_t lead = strBuf[0];
   if (lead < 0x80u)
   {
      *codePoint = (int) lead;
      return 1;
   }

   int32_t expectedLen = 0;
   uint32_t tmp = 0u;
   if ( (lead >= 0xC2u) && (lead <= 0xDFu) )
   {
      expectedLen = 2;
      tmp = (uint32_t) (lead & 0x1Fu);
   }
   else if ( (lead >= 0xE0u) && (lead <= 0xEFu) )
   {
      expectedLen = 3;
      tmp = (uint32_t) (lead & 0x0Fu);
   }
   else if ( (lead >= 0xF0u) && (lead <= 0xF4u) )
   {
      expectedLen = 4;
      tmp = (uint32_t) (lead & 0x07u);
   }
   else
   {
      return ADT_UTF8_INVALID_ENCODING;
   }

   const int32_t checkLen = (bufLen < expectedLen) ? bufLen : expectedLen;
   for (int32_t i = 1; i < checkLen; i++)
   {
      const uint8_t cont = strBuf[i];
      if ( (cont & 0xC0u) != 0x80u )
      {
         return ADT_UTF8_INVALID_ENCODING;
      }
      if (i == 1)
      {
         if ( ((lead == 0xE0u) && (cont < 0xA0u)) ||
              ((lead == 0xEDu) && (cont > 0x9Fu)) ||
              ((lead == 0xF0u) && (cont < 0x90u)) ||
              ((lead == 0xF4u) && (cont > 0x8Fu)) )
         {
            return ADT_UTF8_INVALID_ENCODING;
         }
      }
      tmp = (tmp << 6u) | (uint32_t) (cont & 0x3Fu);
   }

   if (bufLen < expectedLen)
   {
      return 0; //not enough bytes in buffer, try again later
   }

   *codePoint = (int) tmp;
   return expectedLen;
}

static int adt_str_lt_ascii(const adt_str_t *self, const adt_str_t *other)
{
   const uint8_t *strLeft = self->pAlloc;
   const uint8_t *strRight = other->pAlloc;
   int32_t remainLeft = self->s32Cur;
   int32_t remainRight = other->s32Cur;

   while( remainLeft > 0 )
   {
      if ( remainRight == 0 )
      {
         return 1;
      }
      else
      {
         uint8_t leftChr = *strLeft;
         uint8_t rightChr = *strRight;
         if ( leftChr < rightChr )
         {
            return 1;
         }
         else if ( leftChr > rightChr )
         {
            return 0;
         }
         else
         {
            strLeft++;
            strRight++;
            remainLeft--;
            remainRight--;
         }
      }
   }
   return 0;
}

static int adt_str_lt_utf8(const adt_str_t *self, const adt_str_t *other)
{
   const uint8_t *strLeft = self->pAlloc;
   const uint8_t *strRight = other->pAlloc;
   int32_t remainLeft = self->s32Cur;
   int32_t remainRight = other->s32Cur;

   while( remainLeft > 0 )
   {
      if ( remainRight == 0 )
      {
         return 1;
      }
      else
      {
         int32_t leftSize;
         int32_t rightSize;
         int leftCodePoint;
         int rightCodePoint;
         leftSize = adt_utf8_readCodePoint(strLeft, remainLeft, &leftCodePoint);
         rightSize = adt_utf8_readCodePoint(strRight, remainRight, &rightCodePoint);
         if ( (leftSize <= 0) || (rightSize <= 0) )
         {
            return -1; //failed to read a code point
         }
         if ( leftCodePoint < rightCodePoint )
         {
            return 1;
         }
         else if ( leftCodePoint > rightCodePoint )
         {
            return 0;
         }
         else
         {
            assert(leftSize <= remainLeft);
            assert(rightSize <= remainRight);
            strLeft += leftSize;
            strRight += rightSize;
            remainLeft -= leftSize;
            remainRight -= rightSize;
         }
      }
   }
   return 0;
}
