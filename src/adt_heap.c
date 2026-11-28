/*****************************************************************************
* \file      adt_heap.c
* \author    Conny Gustafsson
* \date      2017-06-07
* \brief     Binary heap / priority queue implementation on adt_ary
*
* Copyright (c) 2017-2026 Conny Gustafsson
* SPDX-License-Identifier: MIT
* See LICENSE in project root for full license terms.
******************************************************************************/
//////////////////////////////////////////////////////////////////////////////
// INCLUDES
//////////////////////////////////////////////////////////////////////////////
#include "adt_heap.h"
#include <stdbool.h>
#include <assert.h>
#include <malloc.h>
#include <stddef.h>
#ifdef MEM_LEAK_CHECK
# include "CMemLeak.h"
#endif


//////////////////////////////////////////////////////////////////////////////
// PRIVATE CONSTANTS AND DATA TYPES
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTION PROTOTYPES
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// PRIVATE VARIABLES
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// PUBLIC FUNCTIONS
//////////////////////////////////////////////////////////////////////////////
adt_heap_elem_t* adt_heap_elem_new(void *pItem, uint32_t u32Value){
   adt_heap_elem_t *self;
   self = (adt_heap_elem_t*) malloc(sizeof(adt_heap_elem_t));
   if ( self != NULL ){
      adt_heap_elem_create(self, pItem, u32Value);
   }
   return self;
}

void adt_heap_elem_delete(adt_heap_elem_t *self){
   if (self != NULL){
      adt_heap_elem_destroy(self);
      free(self);
   }
}

void adt_heap_elem_vdelete(void *arg){
   adt_heap_elem_delete((adt_heap_elem_t*) arg);
}

void adt_heap_elem_create(adt_heap_elem_t *self, void *pItem, uint32_t u32Value){
   if (self != NULL){
      self->pItem = pItem;
      self->u32Value = u32Value;
   }
}

void adt_heap_elem_destroy(adt_heap_elem_t *self){
   (void) self;
   //nothing to do (self->pItem is a weak reference)
}


/**
 * resorts the heap starting at startIndex. It propagates upwards (bubble up) toward the root of the tree.
 */
void adt_heap_sort_up(adt_ary_t *heap, const int32_t child_index, const adt_heap_family heap_family){
   if ( (heap != NULL) && (child_index>0) ){
      bool swapItems = false;
      void **ppChild, **ppParent;
      adt_heap_elem_t *pChildElem, *pParentElem;
      //parent index is at floor((child_index-1)/2)
      int32_t parentIndex = (child_index-1)>>1;

      ppChild = adt_ary_get(heap, child_index);
      ppParent = adt_ary_get(heap, parentIndex);
      assert ( (ppChild != NULL) && (ppParent != NULL) );
      pChildElem = *ppChild;
      pParentElem = *ppParent;
      if (heap_family == ADT_MIN_HEAP){
         if (pChildElem->u32Value < pParentElem->u32Value){
            swapItems = true;
         }
      }
      else {
         //implicit ADT_MAX_HEAP
         if (pChildElem->u32Value > pParentElem->u32Value){
            swapItems = true;
         }
      }
      if (swapItems == true){
         //swap parent and child
         void *tmp;
         tmp = *ppChild;
         *ppChild = *ppParent;
         *ppParent = tmp;

         //call recursively on parent (bubble up)
         if (parentIndex > 0) {
            adt_heap_sort_up(heap, parentIndex, heap_family);
         }
      }
   }
}


/**
 * resorts the list starting at startIndex. It propagates downwards toward the leaf elements of the tree.
 */
void adt_heap_sort_down(adt_ary_t *heap, const int32_t parent_index, const adt_heap_family heap_family){
   if ( (heap != NULL) && (parent_index>=0) ){
      int32_t curLen = adt_ary_length(heap);
      if (parent_index < curLen ){
         bool swapLeft = false, swapRight = false;
         void **ppLeft = NULL, **ppRight = NULL, **ppParent;
         adt_heap_elem_t *pParentElem;
         int32_t leftChildIndex, rightChildIndex;
         uint32_t leftChildValue = 0;

         ppParent = adt_ary_get(heap, parent_index);
         assert(ppParent != NULL);
         pParentElem = *ppParent;
         //children indices at 2i+1, 2i+2
         leftChildIndex = (parent_index<<1) + 1;
         rightChildIndex = leftChildIndex + 1;
         if(leftChildIndex < curLen){
            adt_heap_elem_t *pLeftElem;
            ppLeft = adt_ary_get(heap, leftChildIndex);
            assert(ppLeft != NULL);
            pLeftElem = *ppLeft;
            leftChildValue = pLeftElem->u32Value;
            if (heap_family == ADT_MIN_HEAP){
               if (leftChildValue < pParentElem->u32Value){
                  swapLeft = true;
               }
            }
            else {
               //implicit ADT_MAX_HEAP
               if (leftChildValue > pParentElem->u32Value){
                  swapLeft = true;
               }
            }
         }
         if( rightChildIndex < curLen ){
            adt_heap_elem_t *pRightElem;
            ppRight = adt_ary_get(heap, rightChildIndex);
            assert(ppRight != NULL);
            pRightElem = *ppRight;
            if (heap_family == ADT_MIN_HEAP){
               if (pRightElem->u32Value < pParentElem->u32Value){
                  swapRight = true;
               }
            }
            else {
               //implicit ADT_MAX_HEAP
               if (pRightElem->u32Value > pParentElem->u32Value){
                  swapRight = true;
               }
            }
            if ( (swapLeft == true) && (swapRight == true) ){
               //compare which of the two children has the lowest priority
               if (heap_family == ADT_MIN_HEAP){
                  if (pRightElem->u32Value < leftChildValue){
                     swapLeft = false;
                  }
               }
               else {
                  //implicit ADT_MAX_HEAP
                  if (pRightElem->u32Value > leftChildValue){
                     swapLeft = false;
                  }
               }
            }
         }
         if (swapLeft == true){
            //swap parent and left child
            void *tmp;
            tmp = *ppLeft;
            *ppLeft = *ppParent;
            *ppParent = tmp;

            //call recursively on left child (trickle down)
            if ( ( (leftChildIndex<<1) + 1) < curLen) {
               adt_heap_sort_down(heap, leftChildIndex, heap_family);
            }
         }
         else if (swapRight == true){
            //swap parent and left child
            void *tmp;
            tmp = *ppRight;
            *ppRight = *ppParent;
            *ppParent = tmp;

            //call recursively on right child (trickle down)
            if ( ( (rightChildIndex<<1) + 1) < curLen) {
               adt_heap_sort_down(heap, rightChildIndex, heap_family);
            }
         }
         else{
            //do nothing
         }
      }
   }
}

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTIONS
//////////////////////////////////////////////////////////////////////////////



