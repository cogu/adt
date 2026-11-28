# ADT Submodule TODO List

This document tracks identified API gaps, inconsistencies, and proposed enhancements across the `adt` library containers for future branches/releases.

---

## 1. Missing Virtual Destructors (`_vdelete(void *arg)`) (Completed)

Containers supporting dynamic heap allocation (`_new` / `_delete`) should provide a type-erased `void (*)(void*)` destructor wrapper so instances can be stored as element payloads inside other containers (`adt_ary_t`, `adt_list_t`, `adt_hash_t`, `adt_stack_t`) and cleaned up automatically.

- [x] **`adt_stack_vdelete(void *arg)`** in `include/adt_stack.h` & `src/adt_stack.c`:
  - `adt_stack_new` and `adt_stack_delete` exist, but no type-erased virtual destructor wrapper is provided.
- [x] **`adt_u16Map_vdelete(void *arg)`** in `include/adt_map.h` & `src/adt_map.c`:
  - Under heap mode (`#if (!defined(ADT_NO_HEAP_MEM) || (ADT_NO_HEAP_MEM == 0))`), `adt_u16Map_new` and `adt_u16Map_delete` exist, but lacks `_vdelete`.
- [x] **`adt_rbfh_vdelete(void *arg)`** in `include/adt_ringbuf.h` & `src/adt_ringbuf.c`:
  - Dynamically allocated heap ring buffer has `adt_rbfh_new` and `adt_rbfh_delete`, but lacks `_vdelete`.

---

## 2. Missing Emptiness Checks (`_is_empty`) (Completed)

While `_is_empty(const T *self) -> bool` is present in `adt_ary`, `adt_list`, `adt_u32List`, `adt_u32Set`, `adt_hash`, and `adt_str`, several containers lack this standard check:

- [x] **`adt_stack_is_empty(const adt_stack_t *self)`** in `include/adt_stack.h` & `src/adt_stack.c`
- [x] **`adt_bytearray_is_empty(const adt_bytearray_t *self)`** in `include/adt_bytearray.h` & `src/adt_bytearray.c`
- [x] **`adt_bytes_is_empty(const adt_bytes_t *self)`** in `include/adt_bytes.h` & `src/adt_bytes.c`
- [x] **`adt_u16Map_is_empty(const adt_u16Map_t *self)`** in `include/adt_map.h` & `src/adt_map.c`
- [x] **Ring buffer emptiness and fullness checks** in `include/adt_ringbuf.h` & `src/adt_ringbuf.c`:
  - `adt_rbfs_is_empty(const adt_rbfs_t *rbf)` & `adt_rbfs_is_full(const adt_rbfs_t *rbf)`
  - `adt_rbfu16_is_empty(const adt_rbfu16_t *rbf)` & `adt_rbfu16_is_full(const adt_rbfu16_t *rbf)`
  - `adt_rbfh_is_empty(const adt_rbfh_t *self)` & `adt_rbfh_is_full(const adt_rbfh_t *self)`

---

## 3. Sibling Container Asymmetries (Completed)

### A. `adt_list` vs `adt_u32List` (`include/adt_list.h`)
- [x] **`adt_u32List_first(const adt_u32List_t *self)`** & **`adt_u32List_last(const adt_u32List_t *self)`**:
  - `adt_list` provides `adt_list_first()` and `adt_list_last()`, but `adt_u32List` requires manual iteration.
- [x] **`adt_u32List_remove(adt_u32List_t *self, uint32_t item)`**:
  - `adt_list` provides search-and-remove by value (`adt_list_remove`), whereas `adt_u32List` only provides `adt_u32List_erase` by node pointer.

### B. `adt_bytearray` vs `adt_bytes` (`include/adt_bytearray.h`, `include/adt_bytes.h`)
- [x] **`adt_bytes_data_equals(const adt_bytes_t *self, const uint8_t *data, uint32_t dataLen)`**:
  - `adt_bytearray` supports raw buffer comparison via `adt_bytearray_data_equals`, but `adt_bytes` only supports comparison with another `adt_bytes_t` object.
- [x] **`adt_bytearray_pop(adt_bytearray_t *self)`**:
  - `adt_bytearray` has `push()` for appending single bytes, but lacks a corresponding `pop()` (which is present in `adt_str`).

### C. Ring Buffer Parity (`include/adt_ringbuf.h`)
- [x] **`adt_rbfu16_clear(adt_rbfu16_t *rbf)`**:
  - Present in `adt_rbfs` and `adt_rbfh`, but missing in `adt_rbfu16`.
- [x] **`adt_rbfu16_free(const adt_rbfu16_t *rbf)`**:
  - Present in `adt_rbfs` and `adt_rbfh` (returns remaining free element slots), but missing in `adt_rbfu16`.

---

## 4. Naming Inconsistencies & Aliases (Completed)

### A. `_length` vs `_size`
Most containers in `adt` use `_length()` to query element counts (`adt_ary_length`, `adt_list_length`, `adt_u32List_length`, `adt_u32Set_length`, `adt_bytearray_length`, `adt_bytes_length`, `adt_hash_length`, `adt_rbfu16_length`, `adt_rbfh_length`).

Three containers currently use `_size()` instead. Rename the functions to `_length()` and retain `_size` macros for backward compatibility:
- [x] Rename `adt_stack_size` -> `adt_stack_length` and add `#define adt_stack_size adt_stack_length` in `include/adt_stack.h`
- [x] Rename `adt_u16Map_size` -> `adt_u16Map_length` and add `#define adt_u16Map_size adt_u16Map_length` in `include/adt_map.h`
- [x] Rename `adt_rbfs_size` -> `adt_rbfs_length` and add `#define adt_rbfs_size adt_rbfs_length` in `include/adt_ringbuf.h`

### B. Legacy CamelCase Functions
Add snake_case function definitions and retain camelCase aliases for backward compatibility:
- [x] `include/adt_heap.h`:
  - Add `adt_heap_sort_up` / `adt_heap_sort_down`
  - Alias `#define adt_heap_sortUp adt_heap_sort_up`, `#define adt_heap_sortDown adt_heap_sort_down`
- [x] `include/adt_str.h`:
  - Add `adt_str_char_at` (alias `adt_str_charAt`)
  - Add `adt_str_set_encoding` / `adt_str_get_encoding` (alias `adt_str_setEncoding` / `adt_str_getEncoding`)

---

## 5. Type Consistency & Destructor Control (Completed)

- [x] **`adt_u16Map_destructor_enable`** (`include/adt_map.h`):
  - Change signature from `(adt_u16Map_t *self, uint8_t enable)` to `(adt_u16Map_t *self, bool enable)` to match `adt_ary_destructor_enable` and `adt_list_destructor_enable` (include `<stdbool.h>`).
- [x] **Destructor status inspection**:
  - `adt_ary` provides `adt_ary_has_destructor` and `adt_ary_destructor_is_enabled`. Consider adding matching query functions for `adt_list_t` and `adt_u16Map_t`.

---

## 6. String Robustness (Completed)

- [x] **Add unit tests for `adt_str_append(self, self)`**:
  - Cover self-append both when the existing allocation is sufficient and when appending forces the buffer to grow.
- [x] **Handle length overflow in `adt_str_append`**:
  - Check `self->s32Cur + other->s32Cur` before performing the addition and return `ADT_ARRAY_TOO_LARGE_ERROR` when the combined length exceeds `INT32_MAX`.

---

## 7. Const Correctness & Code Hardening (Completed)

Follow the pattern established in `adt_streambuffer` to explicitly qualify parameters and local variables as `const` unless they are mutated during execution.

- [x] **Audit all public function prototypes across `include/*.h`**:
  - Pass-by-value scalar parameters that are read-only should be declared `const` (e.g., `const uint32_t size`, `const int c`, `const uint8_t index`).
  - Read-only container inspection functions should take `const T *self`.
  - Pointers to input buffers should be pointer-to-const (e.g., `const uint8_t *data`).
- [x] **Audit implementations and local variables across `src/*.c`**:
  - Declare local variables as `const` where their values do not change after initialization.
  - Const-qualify local pointers where the pointer itself is not reassigned (`T * const ptr` or `const T * const ptr`).
  - Containers to audit:
    - [x] `adt_ary.h` / `adt_ary.c`
    - [x] `adt_bytearray.h` / `adt_bytearray.c`
    - [x] `adt_bytes.h` / `adt_bytes.c`
    - [x] `adt_error.h` / `adt_error.c`
    - [x] `adt_hash.h` / `adt_hash.c`
    - [x] `adt_heap.h` / `adt_heap.c`
    - [x] `adt_list.h` / `adt_list.c`
    - [x] `adt_map.h` / `adt_map.c`
    - [x] `adt_ringbuf.h` / `adt_ringbuf.c`
    - [x] `adt_set.h` / `adt_set.c`
    - [x] `adt_stack.h` / `adt_stack.c`
    - [x] `adt_str.h` / `adt_str.c`

---

## 8. Parameter Naming Normalization (snake_case without Hungarian Notation) (Completed)

Normalize parameter names across all headers and source files to modern, idiomatic `snake_case`, eliminating legacy Hungarian notation prefixes (`u8`, `u16`, `u32`, `s32`, `p`, `pp`).

- [x] **Remove Hungarian notation prefixes from parameters**:
  - `pItem` / `pVal` -> `item` / `val` / `value`
  - `pData` / `pBuffer` -> `data` / `buffer`
  - `pBegin` / `pEnd` -> `begin` / `end`
  - `pKey` / `u32Hash` -> `key` / `hash`
  - `u32Size` / `u32Length` / `dataLen` / `newLen` -> `size` / `length` / `num_bytes`
  - `u32Index` / `s32Index` -> `index`
  - `pDestructor` / `pComparator` -> `destructor` / `comparator`
- [x] **Normalize camelCase parameter names to snake_case**:
  - Examples: `defaultSlabSize` -> `default_slab_size`, `growthFactor` -> `growth_factor`, `maxBufLen` -> `max_buf_len`.
- [x] **Containers to audit**:
  - [x] `adt_ary.h` / `adt_ary.c`
  - [x] `adt_bytearray.h` / `adt_bytearray.c`
  - [x] `adt_bytes.h` / `adt_bytes.c`
  - [x] `adt_hash.h` / `adt_hash.c`
  - [x] `adt_heap.h` / `adt_heap.c`
  - [x] `adt_list.h` / `adt_list.c`
  - [x] `adt_map.h` / `adt_map.c`
  - [x] `adt_ringbuf.h` / `adt_ringbuf.c`
  - [x] `adt_set.h` / `adt_set.c`
  - [x] `adt_stack.h` / `adt_stack.c`
  - [x] `adt_str.h` / `adt_str.c`

---

## 9. UTF-8 Code-Point Append Support (Completed)

`adt_str` can detect and decode UTF-8, and its set/append functions accept already encoded UTF-8 byte sequences. However, it has no API for encoding a Unicode scalar value as UTF-8. `adt_str_push()` appends only one byte and must not be used for code points above U+00FF.

- [x] **Add `adt_str_push_code_point(adt_str_t *self, uint32_t code_point)`** to `include/adt_str.h` and `src/adt_str.c`:
  - Encode valid Unicode scalar values as one to four UTF-8 bytes.
  - Accept code points in the ranges U+0000 through U+D7FF and U+E000 through U+10FFFF.
  - Reject UTF-16 surrogate code points U+D800 through U+DFFF with `ADT_INVALID_ARGUMENT_ERROR`.
  - Reject values above U+10FFFF with `ADT_INVALID_ARGUMENT_ERROR`.
  - Return `ADT_INVALID_ARGUMENT_ERROR` when `self` is `NULL`.
  - Reserve space for the complete encoded sequence before modifying the string so the append is atomic on allocation failure.
  - Return `ADT_MEM_ERROR` or the applicable reserve error without partially appending a code point.
  - Preserve ASCII encoding for code points through U+007F; set the string encoding to `ADT_STR_ENCODING_UTF8` after appending a multibyte sequence.
  - Keep `adt_str_push()` as the single-byte append API and clarify this distinction in its documentation.
- [x] **Add unit tests for `adt_str_push_code_point()`**:
  - Cover UTF-8 boundaries U+0000, U+007F, U+0080, U+07FF, U+0800, U+D7FF, U+E000, U+FFFF, U+10000, and U+10FFFF.
  - Verify the exact encoded bytes and null-terminated C-string representation.
  - Verify `adt_str_size()` reports encoded byte length while `adt_str_length()` reports Unicode code-point count.
  - Reject U+D800, U+DFFF, U+110000, and a `NULL` string.
  - Verify allocation failure leaves the original string unchanged.

This API is needed by JSON decoders such as `bstr_parse_json_string_literal()`, which must convert `\uXXXX` escapes and UTF-16 surrogate pairs into UTF-8 output without truncating code points to a single byte.

