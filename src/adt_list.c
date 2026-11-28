/*****************************************************************************
* \file      adt_list.c
* \author    Conny Gustafsson
* \date      2017-01-27
* \brief     Doubly-linked list data structure
*
* Copyright (c) 2017-2026 Conny Gustafsson
* SPDX-License-Identifier: MIT
* See LICENSE in project root for full license terms.
******************************************************************************/
//////////////////////////////////////////////////////////////////////////////
// INCLUDES
//////////////////////////////////////////////////////////////////////////////
#include <assert.h>
#include <malloc.h>
#include <stddef.h>
#include "adt_list.h"
#ifdef MEM_LEAK_CHECK
#include "CMemLeak.h"
#endif

//////////////////////////////////////////////////////////////////////////////
// PRIVATE CONSTANTS AND DATA TYPES
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTION PROTOTYPES
//////////////////////////////////////////////////////////////////////////////
static void  adt_list_elem_create(adt_list_elem_t *self, void *item, adt_list_elem_t *next, adt_list_elem_t *prev);
static adt_list_elem_t *adt_list_elem_new(void *item, adt_list_elem_t *next, adt_list_elem_t *prev);
static void  adt_list_elem_delete(adt_list_elem_t *self);

static void  adt_u32List_elem_create(adt_u32List_elem_t *self, const uint32_t item, adt_u32List_elem_t *next, adt_u32List_elem_t *prev);
static adt_u32List_elem_t *adt_u32List_elem_new(const uint32_t item, adt_u32List_elem_t *next, adt_u32List_elem_t *prev);
static void  adt_u32List_elem_delete(adt_u32List_elem_t *self);



//////////////////////////////////////////////////////////////////////////////
// PRIVATE VARIABLES
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// PUBLIC FUNCTIONS
//////////////////////////////////////////////////////////////////////////////

/******* adt_list API *************/
void adt_list_create(adt_list_t *self, void (*destructor)(void*))
{
   if (self != NULL)
   {
      self->pDestructor = destructor;
      self->destructorEnable = true;
      self->pFirst = NULL;
      self->pLast = NULL;
   }
}

void adt_list_destroy(adt_list_t *self)
{
   if (self != NULL)
   {
      adt_list_elem_t *iter = self->pFirst;
      void (*destructor)(void*) = NULL;
      if (iter == NULL)
      {
         return; //empty list
      }
      if ( (self->destructorEnable != false) && (self->pDestructor != NULL) )
      {
         destructor = self->pDestructor;
      }
      while( iter != NULL )
      {
         adt_list_elem_t * const next = iter->pNext;
         if (destructor != NULL)
         {
            destructor(iter->pItem);
         }
         adt_list_elem_delete(iter);
         iter = next;
      }
   }
}

adt_list_t *adt_list_new(void (*destructor)(void*))
{
   adt_list_t * const self = (adt_list_t*) malloc(sizeof(adt_list_t));
   if (self != NULL)
   {
      adt_list_create(self, destructor);
   }
   return self;
}

void adt_list_delete(adt_list_t *self)
{
   if (self != NULL)
   {
      adt_list_destroy(self);
      free(self);
   }
}

void adt_list_vdelete(void *arg)
{
   adt_list_delete((adt_list_t*) arg);
}

void adt_list_destructor_enable(adt_list_t *self, const bool enable){
   if(self != NULL){
      self->destructorEnable = enable;
   }
}

bool adt_list_has_destructor(const adt_list_t *self){
   if(self != NULL){
      return (self->pDestructor != NULL);
   }
   return false;
}

bool adt_list_destructor_is_enabled(const adt_list_t *self){
   if(self != NULL){
      return ((self->pDestructor != NULL) && (self->destructorEnable != false));
   }
   return false;
}


/**
 * inserts at end of the list
 */
adt_error_t adt_list_insert(adt_list_t *self, void *item)
{
   if (self == NULL)
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   adt_list_elem_t * const elem = adt_list_elem_new(item, NULL, self->pLast);
   if (elem == NULL)
   {
      return ADT_MEM_ERROR;
   }
   if (self->pLast == NULL)
   {
      assert(self->pFirst == NULL); //list must be empty if pLast is NULL
      self->pLast = elem;
      self->pFirst = elem;
   }
   else
   {
      self->pLast->pNext = elem;
      self->pLast = elem;
   }
   return ADT_NO_ERROR;
}

/**
 * insert item before iter
 */
adt_error_t adt_list_insert_before(adt_list_t *self, adt_list_elem_t *iter, void *item)
{
   if ((self == NULL) || (iter == NULL))
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   adt_list_elem_t * const elem = adt_list_elem_new(item, iter, iter->pPrev);
   if (elem == NULL)
   {
      return ADT_MEM_ERROR;
   }
   if (iter->pPrev != NULL)
   {
      iter->pPrev->pNext = elem;
   }
   iter->pPrev = elem;
   //adjust pFirst if we are inserting at beginning of list
   if (self->pFirst == iter)
   {
      self->pFirst = elem;
   }
   return ADT_NO_ERROR;
}

/**
 * insert item after iter
 */
adt_error_t adt_list_insert_after(adt_list_t *self, adt_list_elem_t *iter, void *item)
{
   if ((self == NULL) || (iter == NULL))
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   adt_list_elem_t * const elem = adt_list_elem_new(item, iter->pNext, iter);
   if (elem == NULL)
   {
      return ADT_MEM_ERROR;
   }
   if (iter->pNext != NULL)
   {
      iter->pNext->pPrev = elem;
   }
   iter->pNext = elem;
   //adjust pLast in case we are inserting at end of list
   if (iter == self->pLast)
   {
      self->pLast = elem;
   }
   return ADT_NO_ERROR;
}

/**
 * Same as adt_list_insert with the exception that it prevents item from getting added twice to the list
 */
adt_error_t adt_list_insert_unique(adt_list_t *self, void *item)
{
   if (self == NULL)
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   const adt_list_elem_t *iter = self->pFirst; //create a local iterator
   while (iter != NULL)
   {
      if (iter->pItem == item)
      {
         return ADT_NO_ERROR; //item already in list
      }
      iter = iter->pNext;
   }
   return adt_list_insert(self, item);
}

/**
 * returns true if item is found, false otherwise
 */
bool adt_list_remove(adt_list_t *self, const void *item)
{
   if (self != NULL)
   {
      adt_list_elem_t * const iter = adt_list_find(self, item);
      if (iter == NULL)
      {
         return false;
      }
      else
      {
         adt_list_erase(self, iter);
         return true;
      }
   }
   return false;
}

bool adt_list_is_empty(const adt_list_t *self)
{
   if (self != NULL)
   {
#ifdef UNIT_TEST
      assert((self->pFirst == NULL) == (self->pLast == NULL));
#endif
      return (bool) (self->pFirst == NULL);
   }
   return false;
}


void *adt_list_first(const adt_list_t *self)
{
   if ( (self != NULL) && (self->pFirst != NULL))
   {
      return self->pFirst->pItem;
   }
   return NULL;
}

void *adt_list_last(const adt_list_t *self)
{
   if ( (self != NULL) && (self->pLast != NULL) )
   {
      return self->pLast->pItem;
   }
   return NULL;
}

adt_list_elem_t *adt_list_iter_first(const adt_list_t *self)
{
   if (self != NULL)
   {
      return self->pFirst;
   }
   return NULL;
}

adt_list_elem_t *adt_list_iter_last(const adt_list_t *self)
{
   if (self != NULL)
   {
      return self->pLast;
   }
   return NULL;
}

adt_list_elem_t *adt_list_iter_next(const adt_list_elem_t *elem)
{
   if (elem != NULL)
   {
      return elem->pNext;
   }
   return NULL;
}

adt_list_elem_t *adt_list_iter_prev(const adt_list_elem_t *elem)
{
   if (elem != NULL)
   {
      return elem->pPrev;
   }
   return NULL;
}

/**
 * Finds an item in the list and returns an iterator if found.
 */
adt_list_elem_t *adt_list_find(const adt_list_t *self, const void *item)
{
   if (self != NULL)
   {
      adt_list_elem_t *iter = self->pFirst;
      if (iter == NULL)
      {
         return NULL; //empty list
      }
      while(iter != NULL)
      {
         if (iter->pItem == item)
         {
            return iter;
         }
         iter = iter->pNext;
      }
   }
   return NULL;
}

/**
 * Removes the item pointed to by the iterator. The iterator must be pointing to an element in this list.
 */
void adt_list_erase(adt_list_t *self, adt_list_elem_t *elem)
{
   if ( (self != NULL) && (elem != NULL) )
   {
      //disconnect element from list
      if (elem->pPrev != NULL)
      {
         elem->pPrev->pNext = elem->pNext;
      }
      if (elem->pNext != NULL)
      {
         elem->pNext->pPrev = elem->pPrev;
      }
      if (elem == self->pFirst)
      {
         //we are removing the first element, adjust pFirst
         self->pFirst = elem->pNext;
         if (self->pFirst == NULL)
         {
            self->pLast = NULL; //if pFirst becomes 0, then pLast must also be set to 0
         }
      }
      if (elem == self->pLast)
      {
         //last element was removed adjust pLast
         self->pLast = elem->pPrev;
      }
#ifdef UNIT_TEST
      //sanity check, these conditions must be true at all times
      if (self->pFirst == NULL) { assert (self->pLast == NULL); }
      if (self->pLast == NULL) { assert (self->pFirst == NULL); }
#endif
      adt_list_elem_delete(elem);
   }
}

int32_t adt_list_length(const adt_list_t *self)
{
   int32_t result = 0;
   if (self != NULL)
   {
      const adt_list_elem_t *iter = self->pFirst;
      while(iter != NULL)
      {
         ++result;
         iter = iter->pNext;
      }
   }
   return result;
}

void adt_list_clear(adt_list_t *self)
{
   if (self != NULL)
   {
      adt_list_destroy(self);
      self->pFirst = NULL;
      self->pLast = NULL;
   }
}

/******* adt_u32List API *************/
void adt_u32List_create(adt_u32List_t *self)
{
   if (self != NULL)
   {
      self->pFirst = NULL;
      self->pLast = NULL;
   }
}

void adt_u32List_destroy(adt_u32List_t *self)
{
   if (self != NULL)
   {
      adt_u32List_elem_t *iter = self->pFirst;
      if (iter == NULL)
      {
         return; //empty list
      }
      while( iter != NULL )
      {
         adt_u32List_elem_t * const next = iter->pNext;
         adt_u32List_elem_delete(iter);
         iter = next;
      }
   }
}

adt_u32List_t *adt_u32List_new(void)
{
   adt_u32List_t * const self = (adt_u32List_t*) malloc(sizeof(adt_u32List_t));
   if (self != NULL)
   {
      adt_u32List_create(self);
   }
   return self;
}

void adt_u32List_delete(adt_u32List_t *self)
{
   if (self != NULL)
   {
      adt_u32List_destroy(self);
      free(self);
   }
}

void adt_u32List_vdelete(void *arg)
{
   adt_u32List_delete((adt_u32List_t*) arg);
}

/**
 * inserts item at end of list
 */
adt_error_t adt_u32List_insert(adt_u32List_t *self, const uint32_t item)
{
   if (self == NULL)
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   adt_u32List_elem_t * const elem = adt_u32List_elem_new(item, NULL, self->pLast);
   if (elem == NULL)
   {
      return ADT_MEM_ERROR;
   }
   if (self->pLast == NULL)
   {
      assert(self->pFirst == NULL); //list must be empty if pLast is NULL
      self->pLast = self->pFirst = elem;
   }
   else
   {
      self->pLast->pNext = elem;
      self->pLast = elem;
   }
   return ADT_NO_ERROR;
}

adt_error_t adt_u32List_insert_before(adt_u32List_t *self, adt_u32List_elem_t *iter, const uint32_t item)
{
   if ((self == NULL) || (iter == NULL))
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   adt_u32List_elem_t * const elem = adt_u32List_elem_new(item, iter, iter->pPrev);
   if (elem == NULL)
   {
      return ADT_MEM_ERROR;
   }
   if (iter->pPrev != NULL)
   {
      iter->pPrev->pNext = elem;
   }
   iter->pPrev = elem;
   //adjust pFirst if we are inserting at beginning of list
   if (self->pFirst == iter)
   {
      self->pFirst = elem;
   }
   return ADT_NO_ERROR;
}

adt_error_t adt_u32List_insert_after(adt_u32List_t *self, adt_u32List_elem_t *iter, const uint32_t item)
{
   if ((self == NULL) || (iter == NULL))
   {
      return ADT_INVALID_ARGUMENT_ERROR;
   }
   adt_u32List_elem_t * const elem = adt_u32List_elem_new(item, iter->pNext, iter);
   if (elem == NULL)
   {
      return ADT_MEM_ERROR;
   }
   if (iter->pNext != NULL)
   {
      iter->pNext->pPrev = elem;
   }
   iter->pNext = elem;
   //adjust pLast in case we are inserting at end of list
   if (iter == self->pLast)
   {
      self->pLast = elem;
   }
   return ADT_NO_ERROR;
}

bool adt_u32List_remove(adt_u32List_t *self, const uint32_t item)
{
   if (self != NULL)
   {
      adt_u32List_elem_t * const iter = adt_u32List_find(self, item);
      if (iter != NULL)
      {
         adt_u32List_erase(self, iter);
         return true;
      }
   }
   return false;
}

/**
 * Removes the item pointed to by the iterator. The iterator must be pointing to an element in this list (obviously).
 */
void adt_u32List_erase(adt_u32List_t *self, adt_u32List_elem_t *iter)
{
   if ( (self != NULL) && (iter != NULL) )
   {
      //disconnect element from list
      if (iter->pPrev != NULL)
      {
         iter->pPrev->pNext = iter->pNext;
      }
      if (iter->pNext != NULL)
      {
         iter->pNext->pPrev = iter->pPrev;
      }
      if (iter == self->pFirst)
      {
         //we are removing the first element, adjust pFirst
         self->pFirst = iter->pNext;
         if (self->pFirst == NULL)
         {
            self->pLast = NULL; //if pFirst becomes 0, then pLast must also be set to 0
         }
      }
      if (iter == self->pLast)
      {
         //last element was removed adjust pLast
         self->pLast = iter->pPrev;
      }
#ifdef UNIT_TEST
      //sanity check, these conditions must be true at all times
      if (self->pFirst == NULL) { assert (self->pLast == NULL); }
      if (self->pLast == NULL) { assert (self->pFirst == NULL); }
#endif
      adt_u32List_elem_delete(iter);
   }
}

bool adt_u32List_is_empty(const adt_u32List_t *self)
{
   if (self != NULL)
   {
#ifdef UNIT_TEST
      if (self->pFirst == NULL) { assert (self->pLast == NULL); }
      if (self->pLast == NULL) { assert (self->pFirst == NULL); }
#endif
      return (bool) (self->pFirst == NULL);
   }
   return false;
}

uint32_t adt_u32List_first(const adt_u32List_t *self)
{
   if ((self != NULL) && (self->pFirst != NULL))
   {
      return self->pFirst->item;
   }
   return 0u;
}

uint32_t adt_u32List_last(const adt_u32List_t *self)
{
   if ((self != NULL) && (self->pLast != NULL))
   {
      return self->pLast->item;
   }
   return 0u;
}

adt_u32List_elem_t *adt_u32List_iter_first(const adt_u32List_t *self)
{
   if (self != NULL)
   {
      return self->pFirst;
   }
   return NULL;
}

adt_u32List_elem_t *adt_u32List_iter_last(const adt_u32List_t *self)
{
   if (self != NULL)
   {
      return self->pLast;
   }
   return NULL;
}

adt_u32List_elem_t *adt_u32List_iter_next(const adt_u32List_elem_t *elem)
{
   if (elem != NULL)
   {
      return elem->pNext;
   }
   return NULL;
}

adt_u32List_elem_t *adt_u32List_iter_prev(const adt_u32List_elem_t *elem)
{
   if (elem != NULL)
   {
      return elem->pPrev;
   }
   return NULL;
}

/**
 * Finds an item in the list and returns an iterator if found.
 */
adt_u32List_elem_t *adt_u32List_find(const adt_u32List_t *self, const uint32_t item)
{
   if (self != NULL)
   {
      adt_u32List_elem_t *iter = self->pFirst;
      if (iter == NULL)
      {
         return NULL; //empty list
      }
      while(iter != NULL)
      {
         if (iter->item == item)
         {
            return iter;
         }
         iter = iter->pNext;
      }
   }
   return NULL;
}

int32_t adt_u32List_length(const adt_u32List_t *self)
{
   int32_t result = 0;
   if (self != NULL)
   {
      const adt_u32List_elem_t *iter = self->pFirst;
      while(iter != NULL)
      {
         ++result;
         iter = iter->pNext;
      }
   }
   return result;
}

void adt_u32List_clear(adt_u32List_t *self)
{
   if (self != NULL)
   {
      adt_u32List_destroy(self);
      self->pFirst = NULL;
      self->pLast = NULL;
   }
}


//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTIONS
//////////////////////////////////////////////////////////////////////////////
static void adt_list_elem_create(adt_list_elem_t *self, void *item, adt_list_elem_t *next, adt_list_elem_t *prev)
{
   if (self != NULL)
   {
      self->pItem = item;
      self->pNext = next;
      self->pPrev = prev;
   }
}

static adt_list_elem_t *adt_list_elem_new(void *item, adt_list_elem_t *next, adt_list_elem_t *prev)
{
   adt_list_elem_t * const self = (adt_list_elem_t*) malloc(sizeof(adt_list_elem_t));
   if (self != NULL)
   {
      adt_list_elem_create(self, item, next, prev);
   }
   return self;
}

static void adt_list_elem_delete(adt_list_elem_t *self)
{
   if (self != NULL)
   {
      free(self);
   }
}

static void adt_u32List_elem_create(adt_u32List_elem_t *self, const uint32_t item, adt_u32List_elem_t *next, adt_u32List_elem_t *prev)
{
   if (self != NULL)
   {
      self->item = item;
      self->pNext = next;
      self->pPrev = prev;
   }
}

static adt_u32List_elem_t *adt_u32List_elem_new(const uint32_t item, adt_u32List_elem_t *next, adt_u32List_elem_t *prev)
{
   adt_u32List_elem_t * const self = (adt_u32List_elem_t*) malloc(sizeof(adt_u32List_elem_t));
   if (self != NULL)
   {
      adt_u32List_elem_create(self, item, next, prev);
   }
   return self;
}

static void adt_u32List_elem_delete(adt_u32List_elem_t *self)
{
   if (self != NULL)
   {
      free(self);
   }
}
