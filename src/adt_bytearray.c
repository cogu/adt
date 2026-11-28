/*****************************************************************************
* \file      adt_bytearray.c
* \author    Conny Gustafsson
* \date      2015-02-05
* \brief     A mutable byte array
*
* Copyright (c) 2015-2026 Conny Gustafsson
* SPDX-License-Identifier: MIT
* See LICENSE in project root for full license terms.
******************************************************************************/
//////////////////////////////////////////////////////////////////////////////
// INCLUDES
//////////////////////////////////////////////////////////////////////////////
#include "adt_bytearray.h"
#include "adt_bytes.h"
#include <string.h>
#include <malloc.h>
#include <assert.h>
#include <stddef.h>
#ifdef MEM_LEAK_CHECK
#include "CMemLeak.h"
#endif

//////////////////////////////////////////////////////////////////////////////
// PRIVATE CONSTANTS AND DATA TYPES
//////////////////////////////////////////////////////////////////////////////
#define ADT_BYTEARRAY_MIN_CAPACITY 16u
#define ADT_BYTEARRAY_MAX_GROW_SIZE ((uint32_t)32u*1024u*1024u)

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTION PROTOTYPES
//////////////////////////////////////////////////////////////////////////////
static adt_error_t adt_bytearray_realloc(adt_bytearray_t *self, const uint32_t new_len);
static uint32_t adt_bytearray_next_capacity(const uint32_t current_capacity, const uint32_t min_needed);


//////////////////////////////////////////////////////////////////////////////
// PRIVATE VARIABLES
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// PUBLIC FUNCTIONS
//////////////////////////////////////////////////////////////////////////////
void adt_bytearray_create(adt_bytearray_t *self)
{
   if (self != NULL)
   {
      self->pData = NULL;
      self->u32AllocLen = 0u;
      self->u32CurLen = 0u;
      self->u32GrowSize = 0u;
   }
}

void adt_bytearray_destroy(adt_bytearray_t *self)
{
   if (self != NULL)
   {
      if (self->pData != NULL)
      {
         free(self->pData);
         self->pData = NULL;
      }
   }
}

adt_bytearray_t *adt_bytearray_new(void)
{
   adt_bytearray_t * const self = (adt_bytearray_t*) malloc(sizeof(adt_bytearray_t));
   if (self != NULL)
   {
      adt_bytearray_create(self);
   }
   return self;
}

adt_bytearray_t *adt_bytearray_make(const uint8_t *data, const uint32_t num_bytes)
{
   if (data != NULL)
   {
      adt_bytearray_t *self = adt_bytearray_new();
      if (self != NULL)
      {
         const adt_error_t error_code = adt_bytearray_append(self, data, num_bytes);
         if (error_code != ADT_NO_ERROR)
         {
            adt_bytearray_delete(self);
            self = NULL;
         }
      }
      return self;
   }
   return NULL;
}

adt_bytearray_t *adt_bytearray_make_cstr(const char *cstr)
{
   if (cstr != NULL)
   {
      const size_t len = strlen(cstr);
      return adt_bytearray_make((const uint8_t*) cstr, (uint32_t) len);
   }
   return NULL;
}

adt_bytearray_t *adt_bytearray_clone(const adt_bytearray_t *other)
{
   if (other != NULL)
   {
      adt_bytearray_t * const clone = adt_bytearray_make(other->pData, other->u32CurLen);
      if ((clone != NULL) && (other->u32GrowSize > 0u))
      {
         clone->u32GrowSize = other->u32GrowSize;
      }
      return clone;
   }
   return NULL;
}

void adt_bytearray_delete(adt_bytearray_t *self)
{
   if (self != NULL)
   {
      adt_bytearray_destroy(self);
      free(self);
   }
}

void adt_bytearray_vdelete(void *arg)
{
   adt_bytearray_delete((adt_bytearray_t*) arg);
}

void adt_bytearray_set_growth_size(adt_bytearray_t *self, const uint32_t growth_size)
{
   if (self != NULL)
   {
      const uint32_t clamped = (growth_size > ADT_BYTEARRAY_MAX_GROW_SIZE) ? ADT_BYTEARRAY_MAX_GROW_SIZE : growth_size;
      self->u32GrowSize = clamped;
   }
}

adt_error_t adt_bytearray_reserve(adt_bytearray_t *self, const uint32_t new_len){
   if(self != NULL){
      if(new_len > self->u32AllocLen){
         const adt_error_t error_code = adt_bytearray_grow(self, new_len);
         if(error_code != ADT_NO_ERROR){
            return error_code;
         }
      }
      return ADT_NO_ERROR;
   }
   return ADT_INVALID_ARGUMENT_ERROR;
}

adt_error_t adt_bytearray_append(adt_bytearray_t *self, const uint8_t *data, const uint32_t num_bytes){
   if((self != NULL) && (data != NULL) && (num_bytes > 0u)){
      const adt_error_t error_code = adt_bytearray_reserve(self, self->u32CurLen + num_bytes);
      if(error_code == ADT_NO_ERROR){
         uint8_t * const next = self->pData + self->u32CurLen;
         assert(self->u32CurLen <= self->u32AllocLen);
         assert(num_bytes <= self->u32AllocLen - self->u32CurLen);
         memcpy(next, data, num_bytes);
         self->u32CurLen += num_bytes;
      }
      return error_code;
   }
   return ADT_INVALID_ARGUMENT_ERROR;
}

adt_error_t adt_bytearray_trim_left(adt_bytearray_t *self, const uint8_t *src){
   if( (self != NULL) && (src != NULL) && (self->pData <= src) && (src <= self->pData + self->u32CurLen) ){
      /*
       * boundary cases:
       *    pBegin = self->pData
       *    =>
       *       start = 0
       *       remain = self->u32CurLen
       *
       *    pBegin = self->pData+self->u32CurLen
       *    =>
       *       start = self->u32CurLen
       *       remain = 0
       */
      const uint32_t start = (uint32_t) (src - self->pData);
      const uint32_t remain = self->u32CurLen - start;
      if(src == self->pData){
         //no action
         assert(start == 0u);
      }
      else if(remain == 0u){
         //remove all
         self->u32CurLen = 0u;
      }
      else{
         memmove(self->pData, src, remain);
         self->u32CurLen = remain;
      }
      return ADT_NO_ERROR;
   }
   return ADT_INVALID_ARGUMENT_ERROR;
}

/**
 * grows byte array using geometric growth (or fixed chunks if u32GrowSize > 0)
 */
adt_error_t adt_bytearray_grow(adt_bytearray_t *self, const uint32_t min_len)
{
   if (self != NULL)
   {
      if (min_len > self->u32AllocLen)
      {
         uint32_t new_len;
         if (self->u32GrowSize > 0u)
         {
            new_len = self->u32AllocLen;
            while (new_len < min_len)
            {
               if (new_len > (UINT32_MAX - self->u32GrowSize))
               {
                  new_len = UINT32_MAX;
                  break;
               }
               new_len += self->u32GrowSize;
            }
         }
         else
         {
            new_len = adt_bytearray_next_capacity(self->u32AllocLen, min_len);
         }
         return adt_bytearray_realloc(self, new_len);
      }
      return ADT_NO_ERROR;
   }
   return ADT_INVALID_ARGUMENT_ERROR;
}

/**
 * resizes bytearray to new_len
 */
adt_error_t adt_bytearray_resize(adt_bytearray_t *self, const uint32_t new_len)
{
   if (self != NULL)
   {
      if (new_len > self->u32AllocLen)
      {
         const adt_error_t error_code = adt_bytearray_grow(self, new_len);
         if (error_code != ADT_NO_ERROR)
         {
            return error_code;
         }
      }
      self->u32CurLen = new_len;
      return ADT_NO_ERROR;
   }
   return ADT_INVALID_ARGUMENT_ERROR;
}

/**
 * Appends a single uint8_t value to the bytearray
 */
adt_error_t adt_bytearray_push(adt_bytearray_t *self, const uint8_t value)
{
   if(self != NULL)
   {
      const adt_error_t error_code = adt_bytearray_reserve(self, self->u32CurLen + 1u);
      if(error_code == ADT_NO_ERROR)
      {
         uint8_t * const next = self->pData + self->u32CurLen;
         assert(self->u32CurLen < self->u32AllocLen);
         *next = value;
         self->u32CurLen++;
      }
      return error_code;
   }
   return ADT_INVALID_ARGUMENT_ERROR;
}

int adt_bytearray_pop(adt_bytearray_t *self)
{
   if ((self != NULL) && (self->u32CurLen > 0u) && (self->pData != NULL))
   {
      return (int) self->pData[--self->u32CurLen];
   }
   return -1;
}

uint8_t *adt_bytearray_data(const adt_bytearray_t *self){
   if(self != NULL){
      return self->pData;
   }
   return NULL;
}

const uint8_t *adt_bytearray_const_data(const adt_bytearray_t *self)
{
   if (self != NULL)
   {
      return (const uint8_t*) self->pData;
   }
   return NULL;
}

uint32_t adt_bytearray_length(const adt_bytearray_t *self){
   if(self != NULL){
      return self->u32CurLen;
   }
   return 0u;
}

bool adt_bytearray_is_empty(const adt_bytearray_t *self)
{
   return (self == NULL) || (self->u32CurLen == 0u);
}

void adt_bytearray_clear(adt_bytearray_t *self){
   if(self != NULL){
      self->u32CurLen = 0u;
   }
}

/**
 * Returns true if both bytearrays are of equal length and equal content
 */
bool adt_bytearray_equals(const adt_bytearray_t *lhs, const adt_bytearray_t *rhs)
{
   if ( (lhs != NULL) && (rhs != NULL) )
   {
      const uint32_t left_len = adt_bytearray_length(lhs);
      const uint32_t right_len = adt_bytearray_length(rhs);
      if (left_len == right_len)
      {
         if (left_len == 0u)
         {
            return true;
         }
         else
         {
            return (memcmp(lhs->pData, rhs->pData, left_len) == 0);
         }
      }
   }
   return false;
}

bool adt_bytearray_data_equals(const adt_bytearray_t *self, const uint8_t *data, const uint32_t num_bytes)
{
   if ( (self != NULL) && (data != NULL) )
   {
      const uint32_t my_len = adt_bytearray_length(self);
      if (my_len == num_bytes)
      {
         const uint8_t * const my_data = self->pData;
         if (my_len == 0u)
         {
            return true;
         }
         else
         {
            return (memcmp(my_data, data, my_len) == 0);
         }
      }
   }
   return false;
}

struct adt_bytes_tag *adt_bytearray_bytes(const adt_bytearray_t *self)
{
   if (self != NULL)
   {
      return adt_bytes_new(self->pData, self->u32CurLen);
   }
   return NULL;
}

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTIONS
//////////////////////////////////////////////////////////////////////////////

static adt_error_t adt_bytearray_realloc(adt_bytearray_t *self, const uint32_t new_len) {
   if (self != NULL) {
      uint8_t * const new_data = (uint8_t*) malloc(new_len);
      if(new_data != NULL){
         if(self->pData != NULL) {
            const uint32_t copy_len = (new_len < self->u32CurLen) ? new_len : self->u32CurLen;
            memcpy(new_data, self->pData, copy_len);
            free(self->pData);
         }
         self->pData = new_data;
         self->u32AllocLen = new_len;
      }
      else {
         return ADT_MEM_ERROR;
      }
      return ADT_NO_ERROR;
   }
   return ADT_INVALID_ARGUMENT_ERROR;
}

static uint32_t adt_bytearray_next_capacity(const uint32_t current_capacity, const uint32_t min_needed)
{
   uint32_t new_capacity = (current_capacity < ADT_BYTEARRAY_MIN_CAPACITY) ? ADT_BYTEARRAY_MIN_CAPACITY : current_capacity;
   while (new_capacity < min_needed)
   {
      if (new_capacity >= ADT_BYTEARRAY_MAX_GROW_SIZE)
      {
         if (new_capacity > (UINT32_MAX - ADT_BYTEARRAY_MAX_GROW_SIZE))
         {
            new_capacity = UINT32_MAX;
            break;
         }
         new_capacity += ADT_BYTEARRAY_MAX_GROW_SIZE;
      }
      else
      {
         if (new_capacity > (ADT_BYTEARRAY_MAX_GROW_SIZE / 2u))
         {
            new_capacity = ADT_BYTEARRAY_MAX_GROW_SIZE;
         }
         else
         {
            new_capacity *= 2u;
         }
      }
   }
   return new_capacity;
}
