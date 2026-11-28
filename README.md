![unit tests](https://github.com/cogu/adt/workflows/unit%20tests/badge.svg)
[![Documentation Status](https://readthedocs.org/projects/c-adt/badge/?version=latest)](https://c-adt.readthedocs.io/en/latest/?badge=latest)

# ADT

Abstract data types for the C programming language.

Online documentation and API reference: **[c-adt.readthedocs.io](https://c-adt.readthedocs.io/)**

## What is it?

**ADT** provides platform-independent and compiler-independent abstract data types for the C programming language (C99 and later). It offers a rich suite of containers designed for both standard application development and resource-constrained embedded systems:

* **Generic Object Containers (`void*`)**: Dynamic pointer array (`adt_ary_t`), hash table with string keys (`adt_hash_t`), doubly-linked list (`adt_list_t`), LIFO stack (`adt_stack_t`), and binary heap priority queue (`adt_heap_t`).
* **Byte & String Buffers**: Mutable resizable byte array (`adt_bytearray_t`), immutable byte buffer (`adt_bytes_t`), rolling byte stream buffer (`adt_streambuffer_t`), and UTF-8/ASCII string container (`adt_str_t`).
* **Embedded & Zero-Heap Containers**: Static element ring buffer (`adt_rbfs_t`), embedded 16-bit ring buffer (`adt_rbfu16_t`), and sorted-array key-value map (`adt_u16Map_t`).
* **Specialized Value Containers**: 32-bit integer linked list (`adt_u32List_t`), unique 32-bit integer set (`adt_u32Set_t`), and dynamically resizing heap ring buffer (`adt_rbfh_t`).

### Available Data Structures

| Name | Header | Storage Type | Requires Heap | Description |
|------|--------|--------------|---------------|-------------|
| `adt_ary_t` | `adt_ary.h` | Objects (`void*`) | Yes | Contiguous pointer array with O(1) random access |
| `adt_bytearray_t` | `adt_bytearray.h` | Bytes (`uint8_t`) | Yes | Mutable byte array with geometric growth |
| `adt_bytes_t` | `adt_bytes.h` | Bytes (`uint8_t`) | Yes | Immutable byte array |
| `adt_streambuffer_t` | `adt_streambuffer.h` | Bytes (`uint8_t`) | Yes | Multi-slab rolling byte stream buffer for zero-copy I/O and framing |
| `adt_str_t` | `adt_str.h` | Characters (`char*`) | Yes | Dynamic UTF-8 / ASCII string container |
| `adt_hash_t` | `adt_hash.h` | Objects (`void*`) | Yes | Hash table with string keys |
| `adt_u16Map_t` | `adt_map.h` | Objects (`void*`) | No | Sorted-array map for `uint16_t` keys |
| `adt_list_t` | `adt_list.h` | Objects (`void*`) | Yes | Doubly-linked list for mid-sequence edits |
| `adt_u32List_t` | `adt_list.h` | Values (`uint32_t`) | Yes | Specialized linked list for 32-bit integers |
| `adt_stack_t` | `adt_stack.h` | Objects (`void*`) | Yes | LIFO stack for generic pointers |
| `adt_heap_t` | `adt_heap.h` | Objects (`void*`) | Yes | Binary heap priority queue |
| `adt_rbfs_t` | `adt_ringbuf.h` | Elements (`uint8_t*`) | No | Static circular FIFO buffer (zero heap) |
| `adt_rbfu16_t` | `adt_ringbuf.h` | Values (`uint16_t`) | No | Embedded circular buffer for `uint16_t` (zero heap) |
| `adt_rbfh_t` | `adt_ringbuf.h` | Elements (`uint8_t*`) | Yes | Heap-allocated circular FIFO buffer |
| `adt_u32Set_t` | `adt_set.h` | Values (`uint32_t`) | Yes | Unique set of 32-bit integers |
| `adt_u16_partition_t` | `adt_partition.h` | Boundaries (`uint16_t`) | Yes | Contiguous partition index for 16-bit offset intervals |
| `adt_u32_partition_t` | `adt_partition.h` | Boundaries (`uint32_t`) | Yes | Contiguous partition index for 32-bit offset intervals |
| `adt_u16_range_list_t` | `adt_range_list.h` | Ranges (`adt_u16_range_t`) | Yes | Sorted disjoint range list with coalescing for 16-bit offsets |
| `adt_u32_range_list_t` | `adt_range_list.h` | Ranges (`adt_u32_range_t`) | Yes | Sorted disjoint range list with coalescing for 32-bit offsets |

> **Embedded Development Note**: Data structures with **Requires Heap: No** (such as `adt_rbfs_t`, `adt_rbfu16_t`, and `adt_u16Map_t`) or those initialized via in-place `*_create` / `*_destroy` functions operate completely without dynamic heap allocation (`malloc` / `free`), making them safe for microcontrollers, safety-critical code, and real-time systems.

## Where is it used?

* [cogu/amber](https://github.com/cogu/amber)
* [cogu/bstr](https://github.com/cogu/bstr)
* [cogu/c-apx](https://github.com/cogu/c-apx)
* [cogu/cutil](https://github.com/cogu/cutil)
* [cogu/dtl_json](https://github.com/cogu/dtl_json)
* [cogu/dtl_type](https://github.com/cogu/dtl_type)

## Dependencies

None, except for a C compiler.

## Related projects

If you are looking for higher level data types in C you can check out the [cogu/dtl_type](https://github.com/cogu/dtl_type) project. It offers reference-counted variables with an easy to use API. It internally uses ADT for data storage.

## Building with CMake

### Using CMake Presets (Clang + Ninja)

The presets use `cmake/clang-toolchain.cmake` to auto-detect Clang (`clang-22`, `clang-21`, or `clang`) and the matching `clang-tidy` version. Pass `-DADT_CLANG_VERSION=21` (or `22`) to pin a specific major version.

```bash
# Run unit tests
cmake --preset clang-test && cmake --build --preset clang-test && ctest --preset clang-test

# Address and Undefined Behavior Sanitizers (ASan + UBSan)
cmake --preset clang-asan && cmake --build --preset clang-asan && ctest --preset clang-asan

# Static Analysis
cmake --preset clang-tidy && cmake --build --preset clang-tidy

# Pin a specific Clang version (for example: Clang 21)
cmake --preset clang-test -DADT_CLANG_VERSION=21
```

### Manual CMake Workflows (Linux and Windows)

For Windows, use a "Native tools command prompt" from your Visual Studio installation. It comes with a cmake binary that
by default chooses the appropriate compiler version.

#### Running unit tests

```bash
cmake -S . -B build-test -GNinja -DUNIT_TEST=ON
cmake --build build-test
ctest --test-dir build-test --output-on-failure
```

#### Measuring Code Coverage (gcov)

Configure with `--coverage` compiler and linker flags:

```sh
cmake -S . -B build-cov -DUNIT_TEST=ON \
  -DCMAKE_C_FLAGS="--coverage" \
  -DCMAKE_EXE_LINKER_FLAGS="--coverage"
```

Build and run tests:

```sh
cmake --build build-cov && ctest --test-dir build-cov --output-on-failure
```

Analyze coverage with `gcov`:

```sh
# For a single file:
gcov -o build-cov/CMakeFiles/adt.dir/src/adt_stack.c.o src/adt_stack.c

# For all source files:
for f in src/*.c; do gcov -o build-cov/CMakeFiles/adt.dir/src/$(basename $f).o $f; done
```

`gcov` prints the summary percentage to stdout and produces annotated `.gcov` files (e.g. `adt_stack.c.gcov`) in the current working directory. Untested lines are highlighted with `#####:`.

#### Building a release version of the ADT library

Configure:

```sh
cmake -S . -B build -GNinja -DCMAKE_BUILD_TYPE=Release
```

Build:

```sh
cmake --build build --target adt
```

### ADT CMake Options

CMake options can be set from command line or using a CMake GUI tool (such as ccmake for Linux).

#### Generic Options

| CMake Option         | Usage                                  | Description                                      |
|----------------------|----------------------------------------|--------------------------------------------------|
| LEAK_CHECK           | -DLEAK_CHECK=ON                        | Enables memory leak check detection              |
| UNIT_TEST            | -DUNIT_TEST=ON                         | Activates UNIT_TEST preprocessor define          |
| ADT_NO_HEAP_MEM      | -DADT_NO_HEAP_MEM=ON                   | Disable heap memory allocation (zero-heap mode)  |
| ADT_SANITIZERS       | -DADT_SANITIZERS="address,undefined"   | Enables sanitizers for GCC or Clang              |
| ADT_CLANG_VERSION    | -DADT_CLANG_VERSION=21                 | Pin Clang/clang-tidy major version (toolchain)   |
| ADT_ENABLE_CLANG_TIDY| -DADT_ENABLE_CLANG_TIDY=ON             | Enable clang-tidy static analysis                |
| ENABLE_MSVC_ANALYZE  | -DENABLE_MSVC_ANALYZE=ON               | Enables MSVC static code analysis (/analyze)     |

#### Embedded & Zero-Heap Support (`ADT_NO_HEAP_MEM`)

By default, all data structures (including `adt_ringbuf.c` and `adt_map.c`) are compiled into the ADT library with dynamic heap features enabled.

For small embedded microcontrollers or safety-critical software where dynamic heap allocation (`malloc`/`free`) is prohibited:
- Pass `-DADT_NO_HEAP_MEM=ON` in CMake (or define `ADT_NO_HEAP_MEM=1` when compiling individual source files).
- This strips out all heap-dependent APIs (`adt_rbfh_*`, `adt_u16Map_new`, `adt_u16Map_delete`, `adt_u16Map_vdelete`) while keeping all zero-heap containers and functions (`adt_rbfs_*`, `adt_rbfu16_*`, `adt_u16Map_create`, etc.) fully functional with zero dynamic allocation.

#### ADT Benchmarks

When `-DUNIT_TEST=ON` is set, a dedicated benchmark executable `adt_perf` is built. It benchmarks insertion, lookup, and sorting across `adt_hash`, `adt_ary`, `adt_set`, and `adt_map`.

Run directly:

```sh
./build/clang-test/adt_perf
```

Or run via CTest:

```sh
ctest --test-dir build/clang-test -L benchmark --output-on-failure --verbose
```