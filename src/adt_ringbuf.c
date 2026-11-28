/*****************************************************************************
* \file      adt_ringbuf.c
* \author    Conny Gustafsson
* \date      2013-12-19
* \brief     Ringbuffer data structure
*
* Copyright (c) 2013-2026 Conny Gustafsson
* SPDX-License-Identifier: MIT
* See LICENSE in project root for full license terms.
******************************************************************************/
//////////////////////////////////////////////////////////////////////////////
// INCLUDES
//////////////////////////////////////////////////////////////////////////////
#include <assert.h>
#include <string.h>
#include <stddef.h>
#if (!defined(ADT_NO_HEAP_MEM) || (ADT_NO_HEAP_MEM == 0))
#include <malloc.h>
#include <limits.h>
#endif
#include "adt_ringbuf.h"
#ifdef MEM_LEAK_CHECK
#include "CMemLeak.h"
#endif

//////////////////////////////////////////////////////////////////////////////
// PRIVATE CONSTANTS AND DATA TYPES
//////////////////////////////////////////////////////////////////////////////
#define RBFH_NUM_ACCEPTED_LENGTHS 8

#ifndef ADT_RBFSH_MIN_NUM_ELEM
#define ADT_RBFSH_MIN_NUM_ELEM ADT_RBFSH_MIN_NUM_ELEMS_DEFAULT
#endif

#ifndef ADT_RBFSH_MAX_NUM_ELEM
#define ADT_RBFSH_MAX_NUM_ELEM ADT_RBFSH_MAX_NUM_ELEM_DEFAULT
#endif

#ifdef UNIT_TEST
#define DYN_STATIC
#else
#define DYN_STATIC static
#endif

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTION PROTOTYPES
//////////////////////////////////////////////////////////////////////////////
#if (!defined(ADT_NO_HEAP_MEM) || (ADT_NO_HEAP_MEM == 0))
static adt_error_t adt_rbfh_grow(adt_rbfh_t *self);
static void adt_rbfh_swapBuffers(adt_rbfh_t *self, uint8_t *new_alloc_buf, const uint16_t new_alloc_len);
DYN_STATIC  uint16_t adt_rbfh_nextLen(const uint16_t wanted);
#endif


//////////////////////////////////////////////////////////////////////////////
// PRIVATE VARIABLES
//////////////////////////////////////////////////////////////////////////////



//////////////////////////////////////////////////////////////////////////////
// PUBLIC FUNCTIONS
//////////////////////////////////////////////////////////////////////////////

adt_error_t adt_rbfs_create(adt_rbfs_t *rbf, uint8_t *buffer, const uint16_t num_elem, const uint8_t elem_size)
{
   if ((rbf == NULL) || (buffer == NULL) || (num_elem == 0u) || (elem_size == 0u))
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   rbf->u8Buffer = buffer;
   rbf->u8ReadPtr = buffer;
   rbf->u8WritePtr = buffer;
   rbf->u8ElemSize = elem_size;
   rbf->u16MaxNumElem = num_elem;
   rbf->u16NumElem = 0u;
   return ADT_NO_ERROR;
}

adt_error_t adt_rbfs_insert(adt_rbfs_t *rbf, const uint8_t *data)
{
   if ((rbf == NULL) || (data == NULL))
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   const uint8_t * const end_ptr = rbf->u8Buffer + (((size_t) rbf->u16MaxNumElem) * rbf->u8ElemSize);

   if (rbf->u16NumElem >= rbf->u16MaxNumElem)
   {
      return ADT_OVERFLOW_ERROR;
   }

   rbf->u16NumElem++;

   //copy data from elem to buffer
   const uint8_t *src = data;
   for (uint8_t i = 0u; i < rbf->u8ElemSize; i++)
   {
      *(rbf->u8WritePtr++) = *(src++);
   }

   if (rbf->u8WritePtr >= end_ptr)
   {
      //rewind
      rbf->u8WritePtr = rbf->u8Buffer;
   }

   return ADT_NO_ERROR;
}

adt_error_t adt_rbfs_remove(adt_rbfs_t *rbf, uint8_t *data)
{
   if ((rbf == NULL) || (data == NULL))
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   const uint8_t * const end_ptr = rbf->u8Buffer + (((size_t) rbf->u16MaxNumElem) * rbf->u8ElemSize);

   if (rbf->u16NumElem == 0u)
   {
      return ADT_UNDERFLOW_ERROR;
   }

   uint8_t *dst = data;
   for (uint8_t i = 0u; i < rbf->u8ElemSize; i++)
   {
      *(dst++) = *(rbf->u8ReadPtr++);
   }

   if (rbf->u8ReadPtr >= end_ptr)
   {
      //rewind
      rbf->u8ReadPtr = rbf->u8Buffer;
   }

   rbf->u16NumElem--;
   return ADT_NO_ERROR;
}

uint16_t adt_rbfs_length(const adt_rbfs_t *rbf)
{
   return rbf->u16NumElem;
}

uint16_t adt_rbfs_free(const adt_rbfs_t *rbf)
{
   return (uint16_t) (rbf->u16MaxNumElem - rbf->u16NumElem);
}

adt_error_t adt_rbfs_peek(const adt_rbfs_t *rbf, uint8_t *data)
{
   if ((rbf == NULL) || (data == NULL))
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   const uint8_t *read_ptr = rbf->u8ReadPtr;

   if (rbf->u16NumElem == 0u)
   {
      return ADT_UNDERFLOW_ERROR;
   }

   uint8_t *dst = data;
   for (uint8_t i = 0u; i < rbf->u8ElemSize; i++)
   {
      *(dst++) = *(read_ptr++);
   }

   return ADT_NO_ERROR;
}

void adt_rbfs_clear(adt_rbfs_t *rbf)
{
   rbf->u8ReadPtr = rbf->u8Buffer;
   rbf->u8WritePtr = rbf->u8Buffer;
   rbf->u16NumElem = 0u;
}

bool adt_rbfs_is_empty(const adt_rbfs_t *rbf)
{
   return (rbf == NULL) || (rbf->u16NumElem == 0u);
}

bool adt_rbfs_is_full(const adt_rbfs_t *rbf)
{
   return (rbf != NULL) && (rbf->u16NumElem >= rbf->u16MaxNumElem);
}

adt_error_t adt_rbfu16_create(adt_rbfu16_t *rbf, uint16_t *buffer, const uint16_t num_elem){
   if ((rbf != NULL) && (buffer != NULL) && (num_elem > 0u)){
      rbf->u16Buffer = buffer;
      rbf->u16MaxNumElem = num_elem;
      rbf->u16NumElem = 0u;
      rbf->u16ReadPtr = buffer;
      rbf->u16WritePtr = buffer;
      return ADT_NO_ERROR;
   }
   return ADT_INVALID_ARGUMENT_ERROR;
}

adt_error_t adt_rbfu16_insert(adt_rbfu16_t *rbf, const uint16_t data){
   if(rbf != NULL){
      const uint16_t * const end_ptr = rbf->u16Buffer + rbf->u16MaxNumElem;
      if(rbf->u16NumElem >= rbf->u16MaxNumElem){
         //full
         return ADT_OVERFLOW_ERROR;
      }
      rbf->u16NumElem++;
      *rbf->u16WritePtr++ = data;
      if (rbf->u16WritePtr >= end_ptr)
      {
         //rewind
         rbf->u16WritePtr = rbf->u16Buffer;
      }
      return ADT_NO_ERROR;
   }
   return ADT_INVALID_ARGUMENT_ERROR;
}

adt_error_t adt_rbfu16_remove(adt_rbfu16_t *rbf, uint16_t *data){
   if((rbf != NULL) && (data != NULL)){
      const uint16_t * const end_ptr = rbf->u16Buffer + rbf->u16MaxNumElem;
      if(rbf->u16NumElem == 0u){
         //empty
         return ADT_UNDERFLOW_ERROR;
      }
      *data = *rbf->u16ReadPtr++;
      if (rbf->u16ReadPtr >= end_ptr)
      {
         //rewind
         rbf->u16ReadPtr = rbf->u16Buffer;
      }
      rbf->u16NumElem--;
      return ADT_NO_ERROR;
   }
   return ADT_INVALID_ARGUMENT_ERROR;
}

adt_error_t adt_rbfu16_peek(const adt_rbfu16_t *rbf, uint16_t *data){
   if((rbf != NULL) && (data != NULL)){
      if(rbf->u16NumElem == 0u){
         //empty
         return ADT_UNDERFLOW_ERROR;
      }
      *data = *rbf->u16ReadPtr;
      return ADT_NO_ERROR;
   }
   return ADT_INVALID_ARGUMENT_ERROR;
}

uint16_t adt_rbfu16_length(const adt_rbfu16_t *rbf){
   if(rbf != NULL){
      return rbf->u16NumElem;
   }
   return 0u;
}

uint16_t adt_rbfu16_free(const adt_rbfu16_t *rbf)
{
   if (rbf != NULL)
   {
      return (uint16_t)(rbf->u16MaxNumElem - rbf->u16NumElem);
   }
   return 0u;
}

void adt_rbfu16_clear(adt_rbfu16_t *rbf)
{
   if (rbf != NULL)
   {
      rbf->u16ReadPtr = rbf->u16Buffer;
      rbf->u16WritePtr = rbf->u16Buffer;
      rbf->u16NumElem = 0u;
   }
}

bool adt_rbfu16_is_empty(const adt_rbfu16_t *rbf)
{
   return (rbf == NULL) || (rbf->u16NumElem == 0u);
}

bool adt_rbfu16_is_full(const adt_rbfu16_t *rbf)
{
   return (rbf != NULL) && (rbf->u16NumElem >= rbf->u16MaxNumElem);
}

#if (!defined(ADT_NO_HEAP_MEM) || (ADT_NO_HEAP_MEM == 0))
/**
 * Creates new heap-managed ringbuffer containing elements of fixed size (elem_size)
 */
adt_error_t adt_rbfh_create(adt_rbfh_t *self, const uint8_t elem_size)
{
   return adt_rbfh_create_with_params(self, elem_size, ADT_RBFSH_MIN_NUM_ELEM, ADT_RBFSH_MAX_NUM_ELEM);
}

/**
 * More advanced constructor which allows user to select lower and upper limit of the number of elements
 * When max_num_elems is 0, it is treated as if it has no upper limit
 */
adt_error_t adt_rbfh_create_with_params(adt_rbfh_t *self, const uint8_t elem_size, const uint16_t min_num_elems, const uint16_t max_num_elems)
{
   if ( (self != NULL) && (elem_size > 0u) && ( (max_num_elems == 0u) || (max_num_elems > min_num_elems) ) )
   {
      if (min_num_elems > 0u)
      {
         self->u8AllocBuf = (uint8_t*) malloc( ((size_t) elem_size) * min_num_elems);
         if (self->u8AllocBuf == NULL)
         {
            return ADT_MEM_ERROR;
         }
      }
      else
      {
         self->u8AllocBuf = NULL;
      }
      self->u16NumElem = 0u;
      self->u16AllocLen = min_num_elems;
      self->u16MaxNumElem = (max_num_elems == 0u) ? USHRT_MAX : max_num_elems;
      self->u8ElemSize = elem_size;
      self->u8ReadPtr = self->u8AllocBuf;
      self->u8WritePtr = self->u8AllocBuf;
      return ADT_NO_ERROR;
   }
   return ADT_INVALID_ARGUMENT_ERROR;
}

/**
 * Destructor
 */
void adt_rbfh_destroy(adt_rbfh_t *self)
{
   if ( (self != NULL) && (self->u8AllocBuf != NULL) )
   {
      free(self->u8AllocBuf);
   }
}

/**
 * Allocates and returns new ringbuffer allocated from heap.
 */
adt_rbfh_t *adt_rbfh_new(const uint8_t elem_size)
{
   adt_rbfh_t *self = (adt_rbfh_t*) malloc(sizeof(adt_rbfh_t));
   if (self != NULL)
   {
      const adt_buf_err_t result = adt_rbfh_create(self, elem_size);
      if (result != BUF_E_OK)
      {
         free(self);
         self = NULL;
      }
   }
   return self;
}

/**
 * Same as adt_rbfh_new but internally calls adt_rbfh_create_with_params.
 */
adt_rbfh_t *adt_rbfh_new_with_params(const uint8_t elem_size, const uint16_t min_num_elems, const uint16_t max_num_elems)
{
   adt_rbfh_t *self = (adt_rbfh_t*) malloc(sizeof(adt_rbfh_t));
   if (self != NULL)
   {
      const adt_buf_err_t result = adt_rbfh_create_with_params(self, elem_size, min_num_elems, max_num_elems);
      if (result != BUF_E_OK)
      {
         free(self);
         self = NULL;
      }
   }
   return self;
}

/**
 * Deletes ringbuffer created using adt_rbfh_new or adt_rbfh_new_with_params
 */
void adt_rbfh_delete(adt_rbfh_t *self)
{
   if (self != NULL)
   {
      adt_rbfh_destroy(self);
      free(self);
   }
}

/**
 * Type-erased destructor wrapper for adt_rbfh_delete
 */
void adt_rbfh_vdelete(void *arg)
{
   adt_rbfh_delete((adt_rbfh_t*) arg);
}


/**
 * Inserts one element into the ringbuffer
 */
adt_error_t adt_rbfh_insert(adt_rbfh_t *self, const uint8_t *data)
{
   if ((self == NULL) || (data == NULL))
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   if (self->u16NumElem == self->u16AllocLen)
   {
      const adt_error_t result = adt_rbfh_grow(self);
      if (result != ADT_NO_ERROR)
      {
         return result;
      }
   }
   const uint8_t * const end_ptr = self->u8AllocBuf + (((size_t) self->u16AllocLen) * self->u8ElemSize);
   self->u16NumElem++;
   memcpy(self->u8WritePtr, data, (size_t) self->u8ElemSize);
   self->u8WritePtr += self->u8ElemSize;
   if (self->u8WritePtr == end_ptr)
   {
      self->u8WritePtr = self->u8AllocBuf;
   }
   return ADT_NO_ERROR;
}

/**
 * Removes (and copies) oldest element from the ringbuffer.
 */
adt_error_t adt_rbfh_remove(adt_rbfh_t *self, uint8_t *data)
{
   if ((self == NULL) || (data == NULL))
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   if (self->u16NumElem == 0u)
   {
      return ADT_UNDERFLOW_ERROR;
   }
   const uint8_t * const end_ptr = self->u8AllocBuf + (((size_t) self->u16AllocLen) * self->u8ElemSize);
   memcpy(data, self->u8ReadPtr, (size_t) self->u8ElemSize);
   self->u8ReadPtr += self->u8ElemSize;
   if (self->u8ReadPtr == end_ptr)
   {
      self->u8ReadPtr = self->u8AllocBuf;
   }
   self->u16NumElem--;
   return ADT_NO_ERROR;
}

/**
 * Copies oldest data element but does not (yet) remove it from the buffer.
 */
adt_error_t adt_rbfh_peek(const adt_rbfh_t *self, uint8_t *data)
{
   if ((self == NULL) || (data == NULL))
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   if (self->u16NumElem == 0u)
   {
      return ADT_UNDERFLOW_ERROR;
   }

   memcpy(data, self->u8ReadPtr, (size_t) self->u8ElemSize);

   return ADT_NO_ERROR;
}

/**
 * Returns the number of elements waiting to be removed/read
 */
uint16_t adt_rbfh_length(const adt_rbfh_t *self)
{
   if (self != NULL)
   {
      return self->u16NumElem;
   }
   return 0u;
}

/**
 * Returns how many elements can still be inserted before internal memory runs out
 */
uint16_t adt_rbfh_free(const adt_rbfh_t *self)
{
   if (self != NULL)
   {
      return (uint16_t) (USHRT_MAX - self->u16NumElem);
   }
   return 0u;
}

/**
 * Clears the ringbuffer and resets internal read and write pointers
 */
void adt_rbfh_clear(adt_rbfh_t *self)
{
   if (self != NULL)
   {
      self->u8ReadPtr = self->u8WritePtr = self->u8AllocBuf;
      self->u16NumElem = 0u;
   }
}

bool adt_rbfh_is_empty(const adt_rbfh_t *self)
{
   return (self == NULL) || (self->u16NumElem == 0u);
}

bool adt_rbfh_is_full(const adt_rbfh_t *self)
{
   return (self != NULL) && (self->u16NumElem >= self->u16MaxNumElem);
}

#endif

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTIONS
//////////////////////////////////////////////////////////////////////////////

#if (!defined(ADT_NO_HEAP_MEM) || (ADT_NO_HEAP_MEM == 0))
static adt_error_t adt_rbfh_grow(adt_rbfh_t *self)
{
   if (self->u16AllocLen == USHRT_MAX)
   {
      return ADT_OVERFLOW_ERROR;
   }
   else
   {
      const uint16_t new_alloc_len = adt_rbfh_nextLen((uint16_t) (self->u16AllocLen + 1u));
      uint8_t * const new_alloc_buf = (uint8_t*) malloc( ((size_t) self->u8ElemSize) * new_alloc_len);
      if (new_alloc_buf != NULL)
      {
         adt_rbfh_swapBuffers(self, new_alloc_buf, new_alloc_len);
         return ADT_NO_ERROR;
      }
   }
   return ADT_MEM_ERROR;
}


/**
 * When a ring buffer is full both the read pointer and the write pointer are at the same place
 * Copying all data to a new buffer is done in two steps.
 * 1. Copy all data from the read pointer up to the end of buffer
 * 2. Copy all the data from the beginning of the buffer up to the read pointer
 */
static void adt_rbfh_swapBuffers(adt_rbfh_t *self, uint8_t *new_alloc_buf, const uint16_t new_alloc_len)
{
   if ( (self->u8AllocBuf == NULL) || (self->u8ReadPtr == NULL) || (self->u8WritePtr == NULL))
   {
      self->u8AllocBuf = new_alloc_buf;
      self->u16AllocLen = new_alloc_len;
      self->u8ReadPtr = self->u8WritePtr = new_alloc_buf;
      self->u16NumElem = 0u;
   }
   else
   {
      const uint32_t alloc_size = ((uint32_t) self->u16AllocLen) * ((uint32_t) self->u8ElemSize);
      assert(self->u8AllocBuf != NULL);
      assert(alloc_size > 0u);
      const uint8_t * const end_ptr = self->u8AllocBuf + alloc_size;
      assert(self->u8ReadPtr >= self->u8AllocBuf);
      assert(self->u8ReadPtr < end_ptr);
      //Step 1.
      const uint32_t first_copy_len = (uint32_t) (end_ptr - self->u8ReadPtr);
      memcpy(new_alloc_buf, self->u8ReadPtr, first_copy_len);
      uint8_t *mark = new_alloc_buf + first_copy_len;

      //Step 2.
      const uint32_t second_copy_len = (uint32_t) (self->u8ReadPtr - self->u8AllocBuf);
      if (second_copy_len > 0u)
      {
         memcpy(mark, self->u8AllocBuf, second_copy_len);
         mark += second_copy_len;
      }

      //Update pointers and free memory
      free(self->u8AllocBuf);
      self->u8AllocBuf = new_alloc_buf;
      self->u16AllocLen = new_alloc_len;
      self->u8ReadPtr = new_alloc_buf;
      self->u8WritePtr = mark;
   }
}

DYN_STATIC uint16_t adt_rbfh_nextLen(const uint16_t wanted)
{
   static const uint16_t accepted[RBFH_NUM_ACCEPTED_LENGTHS] = {10u, 50u, 100u, 500u, 1000u, 5000u, 10000u, 50000u};
   for (uint8_t i = 0u; i < RBFH_NUM_ACCEPTED_LENGTHS; i++)
   {
      if (accepted[i] >= wanted)
      {
         return accepted[i];
      }
   }
   return USHRT_MAX;
}
#endif
