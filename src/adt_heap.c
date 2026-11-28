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
adt_heap_elem_t *adt_heap_elem_new(void *item, const uint32_t value){
   adt_heap_elem_t * const self = (adt_heap_elem_t*) malloc(sizeof(adt_heap_elem_t));
   if ( self != NULL ){
      adt_heap_elem_create(self, item, value);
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

void adt_heap_elem_create(adt_heap_elem_t *self, void *item, const uint32_t value){
   if (self != NULL){
      self->pItem = item;
      self->u32Value = value;
   }
}

void adt_heap_elem_destroy(adt_heap_elem_t *self){
   (void) self;
   //nothing to do (self->pItem is a weak reference)
}


/**
 * resorts the heap starting at child_index. It propagates upwards (bubble up) toward the root of the tree.
 */
void adt_heap_sort_up(adt_ary_t *heap, const int32_t child_index, const adt_heap_family heap_family){
   if ( (heap != NULL) && (child_index > 0) ){
      bool swap_items = false;
      //parent index is at floor((child_index-1)/2)
      const int32_t parent_index = (child_index - 1) >> 1;

      void ** const child_slot = adt_ary_get(heap, child_index);
      void ** const parent_slot = adt_ary_get(heap, parent_index);
      assert( (child_slot != NULL) && (parent_slot != NULL) );
      const adt_heap_elem_t * const child_elem = (const adt_heap_elem_t*) *child_slot;
      const adt_heap_elem_t * const parent_elem = (const adt_heap_elem_t*) *parent_slot;
      if (heap_family == ADT_MIN_HEAP){
         if (child_elem->u32Value < parent_elem->u32Value){
            swap_items = true;
         }
      }
      else {
         //implicit ADT_MAX_HEAP
         if (child_elem->u32Value > parent_elem->u32Value){
            swap_items = true;
         }
      }
      if (swap_items){
         //swap parent and child
         void * const tmp = *child_slot;
         *child_slot = *parent_slot;
         *parent_slot = tmp;

         //call recursively on parent (bubble up)
         if (parent_index > 0) {
            adt_heap_sort_up(heap, parent_index, heap_family);
         }
      }
   }
}


/**
 * resorts the list starting at parent_index. It propagates downwards toward the leaf elements of the tree.
 */
void adt_heap_sort_down(adt_ary_t *heap, const int32_t parent_index, const adt_heap_family heap_family){
   if ( (heap != NULL) && (parent_index >= 0) ){
      const int32_t cur_len = adt_ary_length(heap);
      if (parent_index < cur_len){
         bool swap_left = false;
         bool swap_right = false;
         void **left_slot = NULL;
         void **right_slot = NULL;
         uint32_t left_child_value = 0u;

         void ** const parent_slot = adt_ary_get(heap, parent_index);
         assert(parent_slot != NULL);
         const adt_heap_elem_t * const parent_elem = (const adt_heap_elem_t*) *parent_slot;
         //children indices at 2i+1, 2i+2
         const int32_t left_child_index = (parent_index << 1) + 1;
         const int32_t right_child_index = left_child_index + 1;
         if(left_child_index < cur_len){
            left_slot = adt_ary_get(heap, left_child_index);
            assert(left_slot != NULL);
            const adt_heap_elem_t * const left_elem = (const adt_heap_elem_t*) *left_slot;
            left_child_value = left_elem->u32Value;
            if (heap_family == ADT_MIN_HEAP){
               if (left_child_value < parent_elem->u32Value){
                  swap_left = true;
               }
            }
            else {
               //implicit ADT_MAX_HEAP
               if (left_child_value > parent_elem->u32Value){
                  swap_left = true;
               }
            }
         }
         if(right_child_index < cur_len){
            right_slot = adt_ary_get(heap, right_child_index);
            assert(right_slot != NULL);
            const adt_heap_elem_t * const right_elem = (const adt_heap_elem_t*) *right_slot;
            if (heap_family == ADT_MIN_HEAP){
               if (right_elem->u32Value < parent_elem->u32Value){
                  swap_right = true;
               }
            }
            else {
               //implicit ADT_MAX_HEAP
               if (right_elem->u32Value > parent_elem->u32Value){
                  swap_right = true;
               }
            }
            if (swap_left && swap_right){
               //compare which of the two children has the higher priority
               if (heap_family == ADT_MIN_HEAP){
                  if (right_elem->u32Value < left_child_value){
                     swap_left = false;
                  }
               }
               else {
                  //implicit ADT_MAX_HEAP
                  if (right_elem->u32Value > left_child_value){
                     swap_left = false;
                  }
               }
            }
         }
         if (swap_left){
            //swap parent and left child
            void * const tmp = *left_slot;
            *left_slot = *parent_slot;
            *parent_slot = tmp;

            //call recursively on left child (trickle down)
            if ( ((left_child_index << 1) + 1) < cur_len ) {
               adt_heap_sort_down(heap, left_child_index, heap_family);
            }
         }
         else if (swap_right){
            //swap parent and right child
            void * const tmp = *right_slot;
            *right_slot = *parent_slot;
            *parent_slot = tmp;

            //call recursively on right child (trickle down)
            if ( ((right_child_index << 1) + 1) < cur_len ) {
               adt_heap_sort_down(heap, right_child_index, heap_family);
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



