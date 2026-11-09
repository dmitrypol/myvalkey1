C Code Structure and Naming Guidelines

# Valkey Reference

• Use upstream Valkey as guidance: https://github.com/valkey-io/valkey
• Consult its source and tests for command behavior, RESP replies, networking,
  and event-loop design when implementing the corresponding functionality.
• Adapt relevant ideas to this project's scope and the structure, naming, and
  testing rules below.
• Use Valkey's Tcl integration tests as guidance for test cases. When adding or
  changing a command, add or update a Tcl integration test in this project that
  sends the command over TCP and verifies its RESP reply and observable effects.
  Adapt cases to the requested functionality and this project's test harness.
• Implement only the requested functionality and the supporting changes it
  requires. Avoid features, abstractions, and complexity for hypothetical future
  needs, including unrelated capabilities from upstream Valkey.
• Choose the simplest correct implementation that satisfies the requested scope
  and this project's coding and testing rules.

# Structure

• One module per concept: module.h (public API) + module.c (implementation).
• Keep files under 500 lines and functions under 20 lines. Prefer a new module
  over growing a large file.
• Everything not declared in the header is static. Expose nothing new in a
  header unless another module needs it.
• Headers use #pragma once and compile on their own.
• Keep source code, tests, and build scripts within 80 characters per line.
  Wrap long expressions and calls without changing behavior. Keep this file
  within the same limit.
• Keep public function declarations in each header in the same order as their
  definitions in the corresponding .c file. The implementation determines the
  order; update the header whenever public functions are added or reordered.
• Define structs in the .c file by default; the header has only a forward
  typedef, such as typedef struct cache cache;
• Put struct fields in the public header only when other modules need them. Use
  module_internal.h when several files in the same module need them.
• Order each .c file as follows:

1. Includes (own header first)
2. Constants and macros
3. Struct definitions
4. Static helpers
5. Public functions

# Naming

• Use snake_case everywhere; UPPER_SNAKE_CASE for macros, constants, and enum
  values.
• Match the module's existing prefix and style. Prefix every public symbol with
  its module: cache_get, CACHE_MAX_KEYS, CONN_STATE_IDLE.
• Functions are verbs: module_verb_object, e.g. conn_read_header.
• Use lifecycle pairs: _create / _destroy, _init / _deinit.
• Booleans read as questions: is_ready, has_expired.
• Name variables for their purpose and meaning. Prefer clarity over brevity;
  avoid single-letter names, including loop counters.
• Name counts and indexes explicitly: notification_count, notification_index.
  Use descriptive names such as event_record and bytes_read.
• Include units in sizes and durations: size_bytes, timeout_ms.
• Avoid shortened words such as ev, cfd, and kq. The only allowed abbreviations
  are len, buf, ctx, and fd.
• Distinguish related concepts with names that are easy to tell apart, such as
  registration and notification.
• Use descriptive names in new and modified code. Apply renames to every
  reference and preserve behavior; keep unrelated naming cleanup out of a change
  unless requested.

# Functions and Errors

• Return 0 on success, negative on failure (or NULL for pointers).
• Output parameters come last and use the out_ prefix; read-only pointers are
  const.
• Use size_t for sizes and fixed-width types for wire formats.
• Document ownership in the header: who allocates and who frees.
• Check every allocation and call.
• Keep fallible operations sequential and explicit. Give each operation its own
  if check; do not chain multiple calls with || or &&.
• When failures need the same resource cleanup, use a single cleanup: label and
  goto cleanup from each failed step. Release resources in reverse order.
• Keep the success path top to bottom, with its return before cleanup.
• Use descriptive helpers for meaningful tasks, rather than hiding a sequence
  of operations inside a combined condition.

# Testing

• Compile cleanly with -Wall -Wextra -Werror.
• Run `make test` after every completed change, including naming-only changes,
  and before reporting completion.
• When adding or changing externally visible command behavior, add or update Tcl
  integration tests in the same change.
• Exercise commands through a real TCP connection using RESP. Verify exact
  replies and observable effects.
• For each command, cover successful requests and relevant error cases,
  including invalid arguments and missing keys.
• For bug fixes, add a regression test when practical.
• Internal refactors that preserve behavior do not require new tests, but
  existing tests must still pass.
• Report the test result. If tests cannot run or fail, explain why.
