Null-terminated string and number-conversion helpers, all implemented in FC's
banked runtime. The two `hex_` functions live here because they are the
hexadecimal siblings of the `str_` converters.

**Static buffer warning:** `str_from_uint`, `hex_from_uint`, and
`str_from_float` each return a pointer into **one private static buffer owned
by that function**. Calling the same function again overwrites the previous
result; different functions do not clobber each other. Copy results with
`str_copy` if you need to keep two at once. None of these are re-entrant or
interrupt-safe.

**ROM string constants:** string literals in a ForceCommand executable live in
the executable image, which is RAM -- fine to mutate. But never pass a literal
to `str_token` from a context where you assumed immutability: it **rewrites the
input** by replacing delimiters with NUL.
