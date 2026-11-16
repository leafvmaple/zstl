# zstl

Minimal C++ STL replacement under `namespace sys`, suitable for freestanding /
OS-kernel use where the system `<vector>`, `<string>`, `<unordered_map>` etc.
are not available.

This library is header-only and always freestanding: there is no hosted mode
and no system STL header dependency. Consumers use the system STL when it is
available, and select zstl when it is unavailable. [mini-cocos](https://github.com/leafvmaple/mini-cocos)
makes that selection through `src/base/ZCStd.h`.

## Scope

Implemented (minimal, just enough for mini-cocos):

- `sys/cstddef.hpp`     - `size_t`, `ptrdiff_t`, `nullptr_t`
- `sys/cstdint.hpp`     - fixed-width integer typedefs
- `sys/type_traits.hpp` - core type traits
- `sys/utility.hpp`     - `move`, `forward`, `swap`, `exchange`, `pair`
- `sys/new.hpp`         - placement new, `nothrow_t`, `nothrow`
- `sys/initializer_list.hpp` - self-contained compiler ABI type
- `sys/iterator.hpp`    - `begin`, `end`, `distance`
- `sys/limits.hpp`      - `numeric_limits<T>` (integers + float)
- `sys/algorithm.hpp`   - `min`, `max`, `clamp`, `sort`, `stable_sort`, `find`, `find_if`, `remove_if`, `for_each`, ...
- `sys/functional.hpp`  - `function<R(Args...)>`, `hash`, `less`, `equal_to`
- `sys/memory.hpp`      - `unique_ptr`, `make_unique`, `default_delete`
- `sys/array.hpp`       - `array<T, N>`
- `sys/inplace_vector.hpp` - C++20 fixed-capacity inline sequence, C++26 core subset
- `sys/intrusive_list.hpp` - C++20 non-owning lists with embedded nodes, stable addresses, typed bidirectional iterators
- `sys/mutex.hpp`       - generic `lock_guard`, `adopt_lock` (runtime supplies locks)
- `sys/cstring.hpp`     - C-string primitives and runtime byte operations
- `sys/cstdarg.hpp`     - compiler variadic ABI, including `va_copy` and `va_end`
- `sys/cassert.hpp`     - fail-fast assertions with an optional diagnostic hook
- `sys/cstdlib.hpp`     - runtime allocation and integer conversion declarations
- `sys/cmath.hpp`       - float/double math runtime declarations and overloads
- `sys/cstdio.hpp`      - runtime output declarations and opaque stream handles
- `sys/vector.hpp`      - `vector<T>`
- `sys/string.hpp`      - `string` (and basic `wstring`)
- `sys/unordered_map.hpp` - chaining hash map
- `sys/set.hpp`         - small sorted-vector backed `set`
- `sys/string_conv.hpp` - `to_string(int)` and friends

Not implemented (intentionally):

- Exceptions: this STL is freestanding-friendly; failure modes are fail-fast.
- Streams (`iostream` / `fstream`).
- `<filesystem>`, `<system_error>`, `<chrono>`.

## Convention

- Namespace: `sys` (not `std`).
- Headers under `include/sys/*.hpp`, no extension collision with C headers.
- No exceptions are thrown; bad allocation triggers a trap (`__builtin_trap`
  / abort).

## Freestanding integration

Use the `include` root; no mode-selection macro is required.
Headers can compile with `-ffreestanding -nostdinc -nostdinc++`.
`sys/new.hpp` provides placement forms and allocation declarations;
the embedding runtime implements ordinary and `sys::nothrow` allocation/deallocation.
Ordinary allocation must fail fast on exhaustion; the nothrow form may return null.
The size/integer types, initializer-list ABI, assertions and runtime declarations
are self-contained. Math, output, allocation/conversion and byte-copy symbols
are defined by the embedding runtime at link time. `sys/cstdarg.hpp` supports
Clang/GCC and MSVC x64 variadic ABIs; initializer lists also follow the
compiler's pointer/count or Microsoft begin/end layout.
`ZSTL_FILE_TYPE` may name the platform's stream
type before including `sys/cstdio.hpp`; otherwise an opaque type is declared.
Consumer-specific adapters (such as STB hooks) belong to the consumer, not zstl.
If the consumer already supplies the C runtime declarations, define
`ZSTL_RUNTIME_DECLARATIONS_PROVIDED` after those declarations. This suppresses
duplicate ABI declarations; it does not select a hosted STL implementation or
include system headers. All consumers of the same program must use the same
runtime declarations and stream type.

`unique_ptr` preserves stateful deleters during moves and constrained conversions.
Stateless non-final deleters use C++17 empty-base optimization. Single objects
and unbounded arrays use their respective deletion forms; borrowing does not extend
lifetime, and the `[[nodiscard]]` release operation transfers cleanup responsibility.
This remains a minimal implementation: custom pointer typedefs and reference-type
deleters are not supplied.

Optional tests: configure with `-DZSTL_BUILD_TESTS=ON`, build and run CTest. The
freestanding smoke target compiles memory, integer, array and vector/initializer-list
headers with `-nostdinc -nostdinc++ -fno-exceptions -fno-rtti`.

`inplace_vector` backports the capacity-fallible core from
[C++26 P0843R14](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p0843r14.html)
to C++20. It supplies default/copy/move construction and assignment, `try_push_back`,
`try_emplace_back`, `pop_back`, `clear`, element access, size/capacity and pointer
iterators. The `try_*` functions return an element pointer or null on capacity
exhaustion; failure neither constructs an element nor moves from the argument.
Only live elements are constructed/destructed. Storage never allocates or moves
when appending. Moves preserve the source size and leave moved-from elements
alive. Zero capacity and move-only/non-default-constructible elements are supported.
Trivially copyable elements retain trivial copying/destruction. This is a subset:
range/initializer-list construction, middle insertion/erasure, comparison, swap,
resize and constexpr element mutation are not implemented. Exception-throwing
overflow APIs are intentionally omitted; this library does not throw exceptions.
New C++20 headers do not change the C++17 baseline of existing headers.

`lock_guard` follows the BasicLockable `lock()`/`unlock()` interface; `adopt_lock`
requires the caller to already hold the lock. It does not implement OS scheduling,
interrupt masking, mutex backends or semaphores. In freestanding mode, `cstring`
implements string/search operations without system headers. The embedding runtime
still defines C ABI `memcpy`, `memmove`, `memset` and `memcmp`, including any
architecture-specific fast paths.

## Intrusive lists

`sys::list_node<T>` borrows its enclosing object; initialize it with `*this`.
`sys::intrusive_list<T, &T::node>` binds one member node at compile time.
It never allocates, copies, moves or destroys values. Nodes and lists are not
copyable/movable. Insert only detached nodes; erase invalidates that iterator
and returns the following iterator. Other iterators remain valid. `unlink()` is
idempotent. Destruction requires detached nodes / empty lists; standard
`assert` diagnoses violations when `NDEBUG` is not defined. Checks never
perform implicit cleanup. Define `ZSTL_ASSERT_FAILURE(expression, file, line)`
before including zstl headers to select the embedding runtime diagnostic;
the default calls the runtime `abort()`. No CPU trap is emitted by the list.
Owners must synchronize updates.
A `list_node<T>` stores two links and an owner pointer, supporting non-standard-layout
objects without compiler-specific member offsets. If a standard-layout object
can declare its node first, it may instead use `sys::first_member_list_node`, which
stores only the two links. Bind it with the same member-pointer list API and
enforce the first-member layout at the object definition. `iterator_to` requires that
object to belong to this list through the selected node. Circular traversal
visits each object once, and must not mutate links; persistently held scheduler
cursors still need explicit invalidation before removing an object.
