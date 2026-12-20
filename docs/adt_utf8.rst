UTF-8 Utilities (adt_utf8)
==========================

Header: ``adt_utf8.h``

Zero-heap RFC-3629 UTF-8 decoding and validation helpers for bounded byte buffers.
This header does not depend on ``malloc`` or ``free`` and is automatically included by ``adt_str.h``.

Functions
---------

.. doxygenfunction:: adt_utf8_read_code_point

.. doxygenfunction:: adt_utf8_find_invalid

.. doxygenfunction:: adt_utf8_is_valid

Example
-------

.. code-block:: c

   #include <stdint.h>
   #include "adt_utf8.h"

   bool validate_label(const uint8_t *buf, size_t len)
   {
       return adt_utf8_is_valid(buf, len);
   }
