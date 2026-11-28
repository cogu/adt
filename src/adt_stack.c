/*****************************************************************************
* \file      adt_stack.c
* \author    Conny Gustafsson
* \date      2013-07-21
* \brief     stack data structure
*
* Copyright (c) 2013-2026 Conny Gustafsson
* SPDX-License-Identifier: MIT
* See LICENSE in project root for full license terms.
******************************************************************************/
//////////////////////////////////////////////////////////////////////////////
// INCLUDES
//////////////////////////////////////////////////////////////////////////////
#include <malloc.h>
#include <assert.h>
#include <string.h>
#include <stddef.h>
#include "adt_stack.h"
#ifdef MEM_LEAK_CHECK
#include "CMemLeak.h"
#endif

//////////////////////////////////////////////////////////////////////////////
// PRIVATE CONSTANTS AND DATA TYPES
//////////////////////////////////////////////////////////////////////////////
#define ADT_STACK_DEFAULT_MIN_LEN 8

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTION PROTOTYPES
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// PRIVATE VARIABLES
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// PUBLIC FUNCTIONS
//////////////////////////////////////////////////////////////////////////////

//Constructor/Destructor
adt_stack_t *adt_stack_new(void (*destructor)(void*)){
   adt_stack_t * const self = (adt_stack_t*) malloc(sizeof(adt_stack_t));
   if(self == NULL){
      return NULL;
   }
   adt_stack_create(self, destructor);
   return self;
}

void adt_stack_delete(adt_stack_t *self){
   if(self != NULL){
      adt_stack_destroy(self);
      free(self);
   }
}

void adt_stack_vdelete(void *arg){
   adt_stack_delete((adt_stack_t*) arg);
}

void adt_stack_create(adt_stack_t *self, void (*destructor)(void*)){
   self->ppAlloc = NULL;
   self->u32AllocLen = 0u;
   self->u32CurLen = 0u;
   self->u32MinLen = ADT_STACK_DEFAULT_MIN_LEN;
   self->pDestructor = destructor;
}

void adt_stack_destroy(adt_stack_t *self){
   void **elem = self->ppAlloc;
   if(self->pDestructor != NULL){
      for(uint32_t i = 0u; i < self->u32CurLen; i++){
         self->pDestructor(*(elem++));
      }
   }
   if(self->ppAlloc != NULL){
      free(self->ppAlloc);
   }
   self->ppAlloc = NULL;
   self->u32AllocLen = 0u;
   self->u32CurLen = 0u;
}

void adt_stack_clear(adt_stack_t *self){
   adt_stack_destroy(self);
}


//Accessors
adt_error_t adt_stack_push(adt_stack_t *self, void *val){
   if(self == NULL) {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   if(self->u32CurLen == self->u32AllocLen){
      const uint32_t next_len = (self->u32AllocLen == 0u) ? self->u32MinLen : (self->u32AllocLen * 2u);
      const adt_error_t result = adt_stack_resize(self, next_len);
      if(result != ADT_NO_ERROR){
         return result;
      }
   }
   assert(self->u32CurLen < self->u32AllocLen);
   assert(self->ppAlloc != NULL);
   self->ppAlloc[self->u32CurLen++] = val;
   return ADT_NO_ERROR;
}

void *adt_stack_top(const adt_stack_t *self){
   if((self != NULL) && (self->u32CurLen > 0u)){
      assert(self->ppAlloc != NULL);
      return self->ppAlloc[self->u32CurLen - 1u];
   }
   return NULL;
}

void *adt_stack_pop(adt_stack_t *self){
   if((self != NULL) && (self->u32CurLen > 0u)){
      assert(self->ppAlloc != NULL);
      return self->ppAlloc[--self->u32CurLen];
   }
   return NULL;
}

//Utility functions
adt_error_t adt_stack_reserve(adt_stack_t *self, const uint32_t length){
   if(self == NULL){
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   self->u32MinLen = length;
   if(self->u32AllocLen < self->u32MinLen){
      return adt_stack_resize(self, self->u32MinLen);
   }
   return ADT_NO_ERROR;
}

adt_error_t adt_stack_resize(adt_stack_t *self, const uint32_t length){
   void **new_alloc = NULL;
   if(self == NULL) {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   if(length == self->u32AllocLen) {
      return ADT_NO_ERROR; //nothing to do
   }

   assert(self->u32AllocLen >= self->u32CurLen);
   if(length > 0u){
      new_alloc = (void**) malloc(length * sizeof(void*));
      if(new_alloc == NULL){
         return ADT_MEM_ERROR;
      }
   }
   if(self->ppAlloc != NULL){
      if(length > self->u32AllocLen){
         //grow
         memcpy(new_alloc, self->ppAlloc, self->u32AllocLen * sizeof(void*));
      }
      else{
         //shrink
         if(self->u32CurLen > length){
            //call destructor on superfluous elements
            if(self->pDestructor != NULL){
               for(uint32_t i = length; i < self->u32CurLen; i++){
                  self->pDestructor(self->ppAlloc[i]);
               }
            }
         }
         if(new_alloc != NULL){
            memcpy(new_alloc, self->ppAlloc, length * sizeof(void*));
         }
      }
      free(self->ppAlloc);
   }
   self->ppAlloc = new_alloc;
   self->u32AllocLen = length;
   if (self->u32CurLen > length) {
      self->u32CurLen = length;
   }
   return ADT_NO_ERROR;
}

uint32_t adt_stack_length(const adt_stack_t *self){
   if(self != NULL){
      return self->u32CurLen;
   }
   return 0u;
}

bool adt_stack_is_empty(const adt_stack_t *self){
   return (self == NULL) || (self->u32CurLen == 0u);
}


//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTIONS
//////////////////////////////////////////////////////////////////////////////
