/*****************************************************************************
* \file      adt_hash.c
* \author    Conny Gustafsson
* \date      2013-06-08
* \brief     hash data structure
*
* Copyright (c) 2013-2026 Conny Gustafsson
* SPDX-License-Identifier: MIT
* See LICENSE in project root for full license terms.
******************************************************************************/
//////////////////////////////////////////////////////////////////////////////
// INCLUDES
//////////////////////////////////////////////////////////////////////////////
#if defined(__unix__) || defined(__linux__) || defined(__APPLE__)
# ifndef _DEFAULT_SOURCE
#  define _DEFAULT_SOURCE
# endif
# ifndef _POSIX_C_SOURCE
#  define _POSIX_C_SOURCE 200809L
# endif
#endif
#include "adt_hash.h"
#include "adt_str.h"
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#ifdef MEM_LEAK_CHECK
#include "CMemLeak.h"
#endif

//////////////////////////////////////////////////////////////////////////////
// PRIVATE CONSTANTS AND DATA TYPES
//////////////////////////////////////////////////////////////////////////////
#ifdef _MSC_VER
#define STRDUP _strdup
#else
#define STRDUP strdup
#endif

//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTION PROTOTYPES
//////////////////////////////////////////////////////////////////////////////
static void adt_hnode_create(adt_hnode_t *node);
static void adt_hnode_destroy(adt_hnode_t *node, void (*destructor)(void*));
static void adt_hnode_destroy_shallow(adt_hnode_t *node);
static adt_hnode_t *adt_hnode_new(void);
static void adt_hnode_delete(adt_hnode_t *node, void (*destructor)(void*));
static void adt_hnode_insert(adt_hnode_t *node, adt_hkey_t *key, const uint32_t hash);
static bool adt_hnode_set(adt_hnode_t *node, const char *key, void *val, const uint32_t hash, void (*destructor)(void*), const bool overwrite);
static adt_hkey_t *adt_hnode_find(const adt_hnode_t *node, const char *key, const uint32_t hash);
static adt_hkey_t *adt_hnode_remove(adt_hnode_t *node, const char *key, const uint32_t hash);
static void adt_hnode_foreach(const adt_hnode_t *node, void (*callback)(const char *key, void *val, void *arg), void *arg);
static void adt_hkey_create(adt_hkey_t *hkey, const char *key, void *value);
static void adt_hkey_destroy(adt_hkey_t *hkey, void (*destructor)(void*));
static adt_hkey_t *adt_hkey_new(const char *key, void *value);
static void adt_hkey_delete(adt_hkey_t *hkey, void (*destructor)(void*));
static uint32_t adt_hash_string(const char *str);

//////////////////////////////////////////////////////////////////////////////
// PRIVATE VARIABLES
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// PUBLIC FUNCTIONS
//////////////////////////////////////////////////////////////////////////////

adt_hash_t *adt_hash_new(void (*destructor)(void*)){
    adt_hash_t * const self = (adt_hash_t*) malloc(sizeof(adt_hash_t));
    if(self != NULL){
        adt_hash_create(self, destructor);
    }
    return self;
}

void adt_hash_delete(adt_hash_t *self){
    if(self != NULL){
        adt_hash_destroy(self);
        free(self);
    }
}

void adt_hash_vdelete(void *arg){
    adt_hash_delete((adt_hash_t*) arg);
}

void adt_hash_create(adt_hash_t *self, void (*destructor)(void*)){
    self->root = adt_hnode_new();
    self->u32Size = 0;
    self->pDestructor = destructor;
    self->iter_depth = -1;
    self->last_error = ADT_NO_ERROR;
    self->iter_hkey = NULL;
}

void adt_hash_destroy(adt_hash_t *self){
    if(self == NULL) return;
    if(self->root != NULL){
        adt_hnode_delete(self->root, self->pDestructor);
        self->root = NULL;
    }
    self->iter_depth = -1;
    self->iter_hkey = NULL;
    self->u32Size = 0;
}

void adt_hash_clear(adt_hash_t *self){
    if(self == NULL) return;
    if(self->root != NULL){
        adt_hnode_delete(self->root, self->pDestructor);
        self->root = NULL;
    }
    self->root = adt_hnode_new();
    self->u32Size = 0;
    self->iter_depth = -1;
    self->last_error = ADT_NO_ERROR;
    self->iter_hkey = NULL;
}

void adt_hash_set(adt_hash_t *self, const char *key, void *val){
    if(self == NULL) return;
    if(key == NULL){
        self->last_error = ADT_INVALID_ARGUMENT_ERROR;
        return;
    }
    const uint32_t hash_val = adt_hash_string(key);
    if(adt_hnode_set(self->root, key, val, hash_val, self->pDestructor, true)){
        self->u32Size++;
    }
    self->last_error = ADT_NO_ERROR;
}

bool adt_hash_insert(adt_hash_t *self, const char *key, void *val){
    if(self == NULL) return false;
    if(key == NULL){
        self->last_error = ADT_INVALID_ARGUMENT_ERROR;
        return false;
    }
    const uint32_t hash_val = adt_hash_string(key);
    if(adt_hnode_set(self->root, key, val, hash_val, self->pDestructor, false)){
        self->u32Size++;
        self->last_error = ADT_NO_ERROR;
        return true;
    }
    self->last_error = ADT_ALREADY_EXISTS_ERROR;
    return false;
}

void **adt_hash_get(const adt_hash_t *self, const char *key){
    if((self != NULL) && (key != NULL)){
        const uint32_t hash_val = adt_hash_string(key);
        adt_hkey_t * const hkey = adt_hnode_find(self->root, key, hash_val);
        if(hkey != NULL){
            return &hkey->val;
        }
    }
    return NULL;
}

void *adt_hash_value(const adt_hash_t *self, const char *key){
   if((self != NULL) && (key != NULL)){
      const uint32_t hash_val = adt_hash_string(key);
      const adt_hkey_t * const hkey = adt_hnode_find(self->root, key, hash_val);
      if(hkey != NULL){
         return hkey->val;
      }
   }
   return NULL;
}

void *adt_hash_remove(adt_hash_t *self, const char *key){
    if(self == NULL) return NULL;
    if(key == NULL){
        self->last_error = ADT_INVALID_ARGUMENT_ERROR;
        return NULL;
    }
    const uint32_t hash_val = adt_hash_string(key);
    adt_hkey_t * const hkey = adt_hnode_remove(self->root, key, hash_val);
    if(hkey != NULL){
        void * const val = hkey->val;
        adt_hkey_delete(hkey, NULL);
        self->u32Size--;
        self->last_error = ADT_NO_ERROR;
        return val;
    }
    self->last_error = ADT_NOT_FOUND_ERROR;
    return NULL;
}

bool adt_hash_erase(adt_hash_t *self, const char *key){
    if(self == NULL) return false;
    if(key == NULL){
        self->last_error = ADT_INVALID_ARGUMENT_ERROR;
        return false;
    }
    const uint32_t hash_val = adt_hash_string(key);
    adt_hkey_t * const hkey = adt_hnode_remove(self->root, key, hash_val);
    if(hkey != NULL){
        adt_hkey_delete(hkey, self->pDestructor);
        self->u32Size--;
        self->last_error = ADT_NO_ERROR;
        return true;
    }
    self->last_error = ADT_NOT_FOUND_ERROR;
    return false;
}

int32_t adt_hash_length(const adt_hash_t *self){
    if(self != NULL){
        return self->u32Size;
    }
    return 0;
}

bool adt_hash_is_empty(const adt_hash_t *self){
    return (self == NULL) || (self->u32Size <= 0);
}

bool adt_hash_exists(const adt_hash_t *self, const char *key){
    if((self != NULL) && (key != NULL)){
        const uint32_t hash_val = adt_hash_string(key);
        const adt_hkey_t * const hkey = adt_hnode_find(self->root, key, hash_val);
        if(hkey != NULL){
            return true;
        }
    }
    return false;
}

void adt_hash_iter_init(adt_hash_t *self){
    if((self != NULL) && (self->root != NULL)){
        self->iter_depth = 0;
        self->iter_frames[0].pNode = self->root;
        self->iter_frames[0].u8Cur = 0u;
        self->iter_hkey = NULL;
    }
}

void **adt_hash_iter_next(adt_hash_t *self, const char **key_out){
    if((self == NULL) || (key_out == NULL)) return NULL;

    while((self->iter_hkey == NULL) && (self->iter_depth >= 0)){
        adt_hit_frame_t * const frame = &self->iter_frames[self->iter_depth];
        adt_hnode_t * const node = frame->pNode;

        if(node->u8Width == 16u){
            if(frame->u8Cur < 16u){
                adt_hnode_t * const child = &node->child.node[frame->u8Cur++];
                if(child->u8Cur > 0u){
                    assert(self->iter_depth < ADT_HASH_MAX_DEPTH);
                    self->iter_depth++;
                    self->iter_frames[self->iter_depth].pNode = child;
                    self->iter_frames[self->iter_depth].u8Cur = 0u;
                }
            }
            else{
                self->iter_depth--;
            }
        }
        else{
            if(frame->u8Cur < node->u8Cur){
                self->iter_hkey = node->child.match[frame->u8Cur++].key;
            }
            else{
                self->iter_depth--;
            }
        }
    }

    if(self->iter_hkey != NULL){
        *key_out = self->iter_hkey->key;
        void ** const val_slot = &self->iter_hkey->val;
        self->iter_hkey = self->iter_hkey->next;
        return val_slot;
    }

    *key_out = NULL;
    return NULL;
}

void adt_hash_foreach(const adt_hash_t *self, void (*callback)(const char *key, void *val, void *arg), void *arg){
    if((self != NULL) && (self->root != NULL) && (callback != NULL)){
        adt_hnode_foreach(self->root, callback, arg);
    }
}

int32_t adt_hash_keys(adt_hash_t *self, adt_ary_t *array){
    const char *key = NULL;
    int32_t i = 0;

    if(self == NULL) return -1;
    if((array == NULL) || adt_ary_destructor_is_enabled(array)){
        self->last_error = ADT_INVALID_ARGUMENT_ERROR;
        return -1;
    }

    adt_hash_iter_init(self);
    adt_ary_clear(array);
    const adt_error_t result = adt_ary_extend(array, adt_hash_length(self));
    if(result != ADT_NO_ERROR){
        self->last_error = result;
        return -1;
    }
    do{
        (void) adt_hash_iter_next(self, &key);
        if(key != NULL){
            adt_ary_set(array, i++, (void*) key);
        }
    }while(key != NULL);

    self->last_error = ADT_NO_ERROR;
    return i;
}

int32_t adt_hash_values(adt_hash_t *self, adt_ary_t *array)
{
    const char *key = NULL;
    int32_t i = 0;

    if(self == NULL) return -1;
    if((array == NULL) || adt_ary_destructor_is_enabled(array)){
        self->last_error = ADT_INVALID_ARGUMENT_ERROR;
        return -1;
    }
    adt_hash_iter_init(self);
    adt_ary_clear(array);
    const adt_error_t result = adt_ary_extend(array, adt_hash_length(self));
    if(result != ADT_NO_ERROR){
        self->last_error = result;
        return -1;
    }
    do{
        void ** const val_slot = adt_hash_iter_next(self, &key);
        if(val_slot != NULL){
            adt_ary_set(array, i++, *val_slot);
        }
    } while(key != NULL);

    self->last_error = ADT_NO_ERROR;
    return i;
}

adt_error_t adt_hash_get_last_error(const adt_hash_t *self)
{
    if (self != NULL)
    {
        return self->last_error;
    }
    return ADT_INVALID_ARGUMENT_ERROR;
}


//////////////////////////////////////////////////////////////////////////////
// PRIVATE FUNCTIONS
//////////////////////////////////////////////////////////////////////////////

static void adt_hnode_create(adt_hnode_t *node){
    assert(node != NULL);
    node->u8Width = 0u;
    node->u8Cur = 0u;
    node->u8Depth = 0u;
    node->child.match = NULL;
}

static adt_hnode_t *adt_hnode_new(void){
    adt_hnode_t * const node = (adt_hnode_t*) malloc(sizeof(adt_hnode_t));
    assert(node != NULL);
    adt_hnode_create(node);
    return node;
}

static void adt_hnode_destroy(adt_hnode_t *node, void (*destructor)(void*)){
    if(node->u8Width < 16u){
        for(uint8_t i = 0u; i < node->u8Cur; i++){
            adt_hkey_t *hkey = node->child.match[i].key;
            while(hkey != NULL){
                adt_hkey_t * const next = hkey->next;
                adt_hkey_delete(hkey, destructor);
                hkey = next;
            }
        }
        if(node->child.match != NULL){
            free(node->child.match);
            node->child.match = NULL;
        }
    }
    else{
        assert(node->u8Width == 16u);
        for(uint8_t i = 0u; i < 16u; i++){
            adt_hnode_destroy(&node->child.node[i], destructor);
        }
        free(node->child.node);
        node->child.node = NULL;
    }
}

static void adt_hnode_destroy_shallow(adt_hnode_t *node){
    if(node->u8Width < 16u){
        if(node->child.match != NULL){
            free(node->child.match);
            node->child.match = NULL;
        }
    }
    else{
        assert(node->u8Width == 16u);
        for(uint8_t i = 0u; i < 16u; i++){
            adt_hnode_destroy_shallow(&node->child.node[i]);
        }
        free(node->child.node);
        node->child.node = NULL;
    }
}

static void adt_hnode_delete(adt_hnode_t *node, void (*destructor)(void*)){
    if(node == NULL) return;
    adt_hnode_destroy(node, destructor);
    free(node);
}

static void adt_hnode_insert(adt_hnode_t *node, adt_hkey_t *key, const uint32_t hash){
    assert(node != NULL);
    assert(key != NULL);
    if(node->u8Width == 16u){
        const uint32_t bits = ((uint32_t) node->u8Depth) * 4u;
        const uint8_t bucket = (uint8_t) ((hash >> bits) & 0xFu);
        adt_hnode_insert(&node->child.node[bucket], key, hash);
    }
    else{
        for(uint8_t i = 0u; i < node->u8Cur; i++){
            if(node->child.match[i].u32Hash == hash){
                adt_hkey_t *hkey = node->child.match[i].key;
                assert(hkey != NULL);
                while(hkey->next != NULL){
                    hkey = hkey->next;
                }
                hkey->next = key;
                return;
            }
        }
        if(node->u8Cur < node->u8Width){
            node->child.match[node->u8Cur].key = key;
            node->child.match[node->u8Cur++].u32Hash = hash;
        }
        else{
            if(node->u8Width == 0u){
                node->u8Width = 1u;
                node->child.match = (adt_hmatch_t*) malloc(sizeof(adt_hmatch_t) * node->u8Width);
                assert(node->child.match != NULL);
                node->child.match[0].key = key;
                node->child.match[0].u32Hash = hash;
                node->u8Cur = 1u;
                return;
            }
            adt_hmatch_t * const old = node->child.match;
            node->u8Width *= 2u;
            if(node->u8Width < 16u){
                node->child.match = (adt_hmatch_t*) malloc(sizeof(adt_hmatch_t) * node->u8Width);
                assert(node->child.match != NULL);
                for(uint8_t i = 0u; i < node->u8Cur; i++){
                    node->child.match[i] = old[i];
                }
                free(old);
                node->child.match[node->u8Cur].key = key;
                node->child.match[node->u8Cur++].u32Hash = hash;
            }
            else{
                assert(node->u8Width == 16u);
                node->child.node = (adt_hnode_t*) malloc(sizeof(adt_hnode_t) * 16u);
                assert(node->child.node != NULL);
                for(uint8_t i = 0u; i < 16u; i++){
                    adt_hnode_create(&node->child.node[i]);
                    node->child.node[i].u8Depth = (uint8_t) (node->u8Depth + 1u);
                }
                assert(node->u8Depth <= 8u);
                const uint32_t bits = ((uint32_t) node->u8Depth) * 4u;
                for(uint8_t i = 0u; i < node->u8Cur; i++){
                    const uint8_t bucket = (uint8_t) ((old[i].u32Hash >> bits) & 0xFu);
                    adt_hnode_insert(&node->child.node[bucket], old[i].key, old[i].u32Hash);
                }
                free(old);
                const uint8_t bucket = (uint8_t) ((hash >> bits) & 0xFu);
                adt_hnode_insert(&node->child.node[bucket], key, hash);
            }
        }
    }
}

static bool adt_hnode_set(adt_hnode_t *node, const char *key, void *val, const uint32_t hash, void (*destructor)(void*), const bool overwrite){
    assert(node != NULL);
    assert(key != NULL);
    if(node->u8Width == 16u){
        const uint32_t bits = ((uint32_t) node->u8Depth) * 4u;
        const uint8_t bucket = (uint8_t) ((hash >> bits) & 0xFu);
        return adt_hnode_set(&node->child.node[bucket], key, val, hash, destructor, overwrite);
    }
    else{
        for(uint8_t i = 0u; i < node->u8Cur; i++){
            if(node->child.match[i].u32Hash == hash){
                adt_hkey_t *hkey = node->child.match[i].key;
                adt_hkey_t *hprev = NULL;
                while(hkey != NULL){
                    if(strcmp(hkey->key, key) == 0){
                        if(overwrite){
                            if((destructor != NULL) && (hkey->val != NULL)){
                                destructor(hkey->val);
                            }
                            hkey->val = val;
                        }
                        return false; // not inserted as new entry
                    }
                    hprev = hkey;
                    hkey = hkey->next;
                }
                // Hash matched, but key string is different (collision)
                hkey = adt_hkey_new(key, val);
                if(hkey == NULL){
                    return false;
                }
                if(hprev != NULL){
                    hprev->next = hkey;
                }
                else{
                    node->child.match[i].key = hkey;
                }
                return true; // inserted new
            }
        }

        adt_hkey_t * const new_key = adt_hkey_new(key, val);
        if(new_key == NULL) return false;

        if(node->u8Cur < node->u8Width){
            node->child.match[node->u8Cur].key = new_key;
            node->child.match[node->u8Cur++].u32Hash = hash;
            return true;
        }
        else{
            if(node->u8Width == 0u){
                node->u8Width = 1u;
                node->child.match = (adt_hmatch_t*) malloc(sizeof(adt_hmatch_t) * node->u8Width);
                assert(node->child.match != NULL);
                node->child.match[0].key = new_key;
                node->child.match[0].u32Hash = hash;
                node->u8Cur = 1u;
                return true;
            }
            adt_hmatch_t * const old = node->child.match;
            node->u8Width *= 2u;
            if(node->u8Width < 16u){
                node->child.match = (adt_hmatch_t*) malloc(sizeof(adt_hmatch_t) * node->u8Width);
                assert(node->child.match != NULL);
                for(uint8_t i = 0u; i < node->u8Cur; i++){
                    node->child.match[i] = old[i];
                }
                free(old);
                node->child.match[node->u8Cur].key = new_key;
                node->child.match[node->u8Cur++].u32Hash = hash;
                return true;
            }
            else{
                assert(node->u8Width == 16u);
                node->child.node = (adt_hnode_t*) malloc(sizeof(adt_hnode_t) * 16u);
                assert(node->child.node != NULL);
                for(uint8_t i = 0u; i < 16u; i++){
                    adt_hnode_create(&node->child.node[i]);
                    node->child.node[i].u8Depth = (uint8_t) (node->u8Depth + 1u);
                }
                assert(node->u8Depth <= 8u);
                const uint32_t bits = ((uint32_t) node->u8Depth) * 4u;
                for(uint8_t i = 0u; i < node->u8Cur; i++){
                    const uint8_t bucket = (uint8_t) ((old[i].u32Hash >> bits) & 0xFu);
                    adt_hnode_insert(&node->child.node[bucket], old[i].key, old[i].u32Hash);
                }
                free(old);
                const uint8_t bucket = (uint8_t) ((hash >> bits) & 0xFu);
                adt_hnode_insert(&node->child.node[bucket], new_key, hash);
                return true;
            }
        }
    }
}

static adt_hkey_t *adt_hnode_find(const adt_hnode_t *node, const char *key, const uint32_t hash){
    if(node == NULL) return NULL;
    if(node->u8Width == 16u){
        const uint8_t bucket = (uint8_t) ((hash >> (((uint32_t) node->u8Depth) * 4u)) & 0xFu);
        return adt_hnode_find(&node->child.node[bucket], key, hash);
    }
    else{
        for(uint8_t i = 0u; i < node->u8Cur; i++){
            if(node->child.match[i].u32Hash == hash){
                adt_hkey_t *hkey = node->child.match[i].key;
                while((hkey != NULL) && (strcmp(hkey->key, key) != 0)){
                    hkey = hkey->next;
                }
                return hkey;
            }
        }
    }
    return NULL;
}

static adt_hkey_t *adt_hnode_remove(adt_hnode_t *node, const char *key, const uint32_t hash){
    adt_hnode_t *parent = NULL;
    adt_hkey_t *hkey = NULL;
    while(node != NULL){
        if(node->u8Width == 16u){
            parent = node;
            const uint8_t bucket = (uint8_t) ((hash >> (((uint32_t) node->u8Depth) * 4u)) & 0xFu);
            node = &node->child.node[bucket];
        }
        else{
            uint8_t i;
            adt_hkey_t *hprev = NULL;
            for(i = 0u; i < node->u8Cur; i++){
                if(node->child.match[i].u32Hash == hash){
                    //hash found
                    hkey = node->child.match[i].key;
                    while((hkey != NULL) && (strcmp(hkey->key, key) != 0)){
                        hprev = hkey;
                        hkey = hkey->next;
                    }
                    break;
                }
            }
            if(hkey != NULL){
                //key found
                if(hprev != NULL){
                    //remove from linked list
                    hprev->next = hkey->next;
                    hkey->next = NULL;
                }
                else if(hkey->next != NULL){
                    //remove from linked list
                    node->child.match[i].key = hkey->next;
                }
                else{
                    //remove from node->child.match array
                    for(uint8_t j = (uint8_t) (i + 1u); j < node->u8Cur; j++){
                        node->child.match[j - 1u] = node->child.match[j];
                    }
                    node->u8Cur--;
                    node->child.match[node->u8Cur].u32Hash = 0u;
                    node->child.match[node->u8Cur].key = NULL;

                    //compact self node
                    if(node->u8Cur == 0u){
                        if(node->child.match != NULL){
                            free(node->child.match);
                            node->child.match = NULL;
                        }
                        node->u8Width = 0u;
                    }
                    else if((node->u8Width > 1u) && (node->u8Cur <= (node->u8Width / 2u))){
                        adt_hmatch_t * const old = node->child.match;
                        node->u8Width /= 2u;
                        node->child.match = (adt_hmatch_t*) malloc(sizeof(adt_hmatch_t) * node->u8Width);
                        assert(node->child.match != NULL);
                        for(uint8_t j = 0u; j < node->u8Cur; j++){
                            node->child.match[j] = old[j];
                        }
                        free(old);
                    }

                    //compact parent node
                    if(parent != NULL){
                        uint8_t count = 0u;
                        assert(parent->u8Width == 16u);
                        for(uint8_t j = 0u; j < 16u; j++){
                            if(parent->child.node[j].u8Width > 8u){
                                //if a child has width > 8 then there is nothing more to do
                                return hkey;
                            }
                            assert(parent->child.node[j].u8Cur <= 8u);
                            count = (uint8_t) (count + parent->child.node[j].u8Cur);
                        }
                        if(count <= 8u){
                            //reduce node from width 16 to width 8
                            adt_hnode_t * const old = parent->child.node;
                            parent->u8Width /= 2u;
                            parent->u8Cur = 0u;
                            parent->child.match = (adt_hmatch_t*) malloc(sizeof(adt_hmatch_t) * parent->u8Width);
                            assert(parent->child.match != NULL);
                            for(uint8_t j = 0u; j < 16u; j++){
                                node = &old[j];
                                for(uint8_t k = 0u; k < node->u8Cur; k++){
                                    parent->child.match[parent->u8Cur++] = node->child.match[k];
                                    assert(parent->u8Cur <= parent->u8Width);
                                }
                                adt_hnode_destroy_shallow(node);
                            }
                            free(old);
                        }
                    }
                }
            }
            return hkey;
        }
    }
    return NULL;
}

static void adt_hnode_foreach(const adt_hnode_t *node, void (*callback)(const char *key, void *val, void *arg), void *arg){
    if(node == NULL) return;
    if(node->u8Width == 16u){
        for(uint8_t i = 0u; i < 16u; i++){
            if((node->child.node[i].u8Cur > 0u) || (node->child.node[i].u8Width == 16u)){
                adt_hnode_foreach(&node->child.node[i], callback, arg);
            }
        }
    }
    else{
        for(uint8_t i = 0u; i < node->u8Cur; i++){
            const adt_hkey_t *hkey = node->child.match[i].key;
            while(hkey != NULL){
                callback(hkey->key, hkey->val, arg);
                hkey = hkey->next;
            }
        }
    }
}

static void adt_hkey_create(adt_hkey_t *hkey, const char *key, void *value){
    if(hkey != NULL){
        hkey->key = STRDUP(key);
        hkey->val = value;
        hkey->next = NULL;
    }
}

static void adt_hkey_destroy(adt_hkey_t *hkey, void (*destructor)(void*)){
    if(hkey != NULL){
        if(hkey->key != NULL) free(hkey->key);
        if((hkey->val != NULL) && (destructor != NULL)) destructor(hkey->val);
    }
}

static adt_hkey_t *adt_hkey_new(const char *key, void *value){
    adt_hkey_t * const hkey = (adt_hkey_t*) malloc(sizeof(adt_hkey_t));
    if(hkey != NULL){
        adt_hkey_create(hkey, key, value);
    }
    return hkey;
}

static void adt_hkey_delete(adt_hkey_t *hkey, void (*destructor)(void*)){
    if(hkey != NULL){
        adt_hkey_destroy(hkey, destructor);
        free(hkey);
    }
}

static uint32_t adt_hash_string(const char *str)
{
    uint32_t hash = 0u;

    for(const char *s = str; *s != '\0'; ++s)
    {
        hash += (uint8_t) *s;
        hash += (hash << 10u);
        hash ^= (hash >> 6u);
    }

    hash += (hash << 3u);
    hash ^= (hash >> 11u);
    hash += (hash << 15u);

    return hash;
}
