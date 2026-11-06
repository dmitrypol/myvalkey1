C Code Structure and Naming Guidelines

Structure
• One module per concept: module.h (public API) + module.c (implementation).
• Files under 500 lines, functions under 20 lines. Split rather than grow.
• Everything not in the header is static.
• Headers use #pragma once and compile on their own.
• Order within each .c file:
1. Includes (own header first)
2. Constants and macros
3. Struct definitions
4. Static helpers
5. Public functions, in header order
• Structs:
◦ Default: defined in the .c file; header has only typedef struct cache cache;
◦ Public header only when other modules need the fields
◦ module_internal.h when several files of the same module need them

Naming
• snake_case everywhere; UPPER_SNAKE_CASE for macros, constants and enum values.
• Prefix every public symbol with its module: cache_get, CACHE_MAX_KEYS, CONN_STATE_IDLE.
• Functions are verbs: module_verb_object, e.g. conn_read_header.
• Lifecycle pairs: _create / _destroy, _init / _deinit.
• Booleans read as questions: is_ready, has_expired.
• Units in names: timeout_ms, size_bytes. No abbreviations beyond len, buf, ctx, fd.

Functions and Errors
• Return 0 on success, negative on failure (or NULL for pointers).
• Output parameters last, prefixed out_; read-only pointers are const.
• Use size_t for sizes, fixed-width types for wire formats.
• Document ownership in the header: who allocates, who frees.
• Check every allocation and call; clean up through one goto cleanup; path, in reverse order.

Agent Rules
• Prefer a new module over growing a large file.
• Match the module's existing prefix and style.
• Expose nothing new in a header unless another module needs it.
• Compile cleanly with -Wall -Wextra -Werror.