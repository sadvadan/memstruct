
# ![memstruct banner](../banner.svg) memstruct DOCUMENT

This document explains how to configure and use the memstruct library.

## Table of contents

- [Overview](#overview)  
- [Features and design](#features-and-design)  
- [Configuration](#configuration)  
- [Usage](#usage)  
- [API reference](#api-reference)  
- [Troubleshooting](#troubleshooting)  
- [Contributing guidelines](#contributing-guidelines)

## Overview

- **Working:** the 'safe ptr' (henceforth called memstruct) carries rich compile-time data in its type system suited to compiler optimizations facilitating either fully compile-time or heavily elided / auto-hoisted / pipelined checks. also, UAF & `NULL` checks are folded within OOB check. memstruct provides thread safe (locks/atomics free, single-write & read-share) semantics to make safe multi-threading feasible in bare metal while also complementing external libraries (pthread etc) on 64-bit builds.

- **API:** `m/M` macro, with 1 symbol overload, provides the unified API -- including access to metadata stored in a thread-safe custom heap arena. `m/M` effectively eliminates the usage of `[/]` (also the dereferencing `*`) in safe code so there is no language level abstraction overhead. *cleaner code*: further, sanity checks during allocations / de-allocations e.g. `if (ptr == NULL)` are performed internally, and need not be repeated by the user.

- **Philosophy:** safety and optimization escalate together. with each O level more static analysis kicks in and the safety and performance guarantees become stronger. also, 'pay what you use' to unlock extra features e.g. locks, ptr-arithmetic, finer diagnosis, etc.

## Features and design

- Flags: opt-out, hardening, and MCU. Literals: metadata size, and max threads.

- Supports: 8-64 bit CPUs | gcc, clang : GNU C99 & ONWS | custom allocators & de-allocators.

- Single‑header: no separate `.c` file needed. no external dependencies. MCU support.

- Guard-rails: non-idiomatic usage and puns warned through linter (gcc & clang) and compiler (gcc only).

- Works across TUs: int `M(foo)` (memory ID) passed around to share memory.

- Thread safety: inherently thread safe using exclusive-writer / shared-read framework (no locks or atomics). this is more than sufficient, but if locks / atomics are really needed, use external libraries (e.g. pthread) and protect critical section as usual.

- Health monitoring: except for on-stack memories, memory IDs aren't recycled. an unboundedly increasing ID score (printed every 1024 allocs in SOFT mode) is likely indicative of poor temporal layout in a program (=> heap fragmentation, etc).

## Limitations

- doesn't support Harvard architecture, MSVC, and Big Endian.

- no GC: every allocation must have a pairing de-allocation (however: 1. omission causes warning; 2. dup-de-allocations are no-op).

- multi-threading model is lock-free. if locks are a requirement include relevant multi-threading library.

## Configuration

- In source, optionally include `#define NMSTRCT` to disable checks. disable locally like so: `#define NMSTRCT` `unsafe code here` `#undef NMSTRCT`.

- Include `#define MSTRCT_SOFT` or `#define MSTRCT_HARD` to choose custom hardening level of error reporting.
    ```
    [ default ]   : print detailed err (with line_no of memsruct genesis site), continue with default "safe", handle mstrct_errno.
    MSTRCT_SOFT   : print detailed err (with line_no of error_site), continue with default "safe", handle mstrct_errno.
    MSTRCT_HARD   : print "BAD", segfault at the error site (get line_no from crash-analysis).
    ```

- Include MCU flag: `#define MSTRCT_MCU` for MCU programming.

- Define literal `MSTRCT_TNO` (number of maximum simultaneous threads over and above main; default: 0) if required. if locks/atomics etc are needed, `#define MSTRCTM` to enable read-write share (or, use locally for critical sections only).

- Define literal `MSTRCT_BLOCK` (reference metadata size in bytes) if required. or, define thread/core-specific `mstrctblock[thread_ID]`. 

- Include `mstrct.h`.

- Alternatively, instead of directives in the source, use flags `-D[FLAG]` directly in makefile.

## Usage

- **Working theory**: a memory array `foo[ I ][ J ][ K ]..` is constructed of two components-

    a) the static part `foo[ ][ J ][ K ]..` that is with constant indexes and part of the memstruct type system, and

    b) the dynamic part `foo[ I ][ ][ ]..` where the single index (may or may not be literal) i is dynamically allocated.

    a standalone memstruct is declared as `m(foo, (J,K..), type)` where `(J,K,..)` is a typical multi-dim static index. dynamic index `I` is implicitly calculated from total allocation size later as e.g. `I=12` in `M(foo, malloc, 48)`.

    for most purposes, the array is a simple 1-D array, so declare memstruct as e.g. `m(foo, 1, type)`, then allocate as e.g. `M(foo, calloc, 48)`, and access as `m(foo,i)`.

    for non-array types, declare the memstruct as e.g. `M(foo, 1, struct foo)`, then allocate as e.g. `M(foo, malloc, 4)`, and access as `m(foo)`.

    for on-stack & global memories, memstruct is declared and allocated in a single statement as: `m(foo, 12, int, auto)`, `m(foo, 12, char, static, __thread)` etc. 

- **Memory sharing:** an int sized metadata ID `M(foo)` is simply passed around. one may also share base_addr & span as `&m(foo)` & `m((foo))` directly. in multithreading, share the ID using `M((foo,TID))` (a void *) where `TID` is a `short` equal to the thread id of the receiving thread.
    ```
    M(bar) = M(foo); // makes bar safely refer the same memory as foo, but retain its type alias

    callee_function(M(foo), other_args); // callee is given foo.id safely to do whatever (single thread)

    pthread_create(&m(threads,i), NULL, native_thread, M((foo, i))); // a pthread example of multithreaded sharing
    ```
    **note**: `M(foo)` throws error if foo is non-static global - as true globals are meant to be accessed directly by name and not indirectly through ID which may also result in aliasing of globals that are inherently `volatile` and hence anti-aliasing.

- **Safe access of data:** 

    `m(foo,index)` is equivalent to `foo[index]`. or `m(foo,(i,j,k..))` to `foo[ i ][ j ][ k ]..`

    Read / write memory: `m(name,index) = value`.
    ```
    // single dim array types
    m(foo,5) = 10;

    // multi-dim array types
    m(bar,(5,7,2)) = 10;
     ```
- **Raw access (w/o checks) of data:** 

    `(&m(foo,0))[i]` is an example of attempted raw access of data: such puns are warned at compile-time. memstruct-returned addresses carry dummy alloc_size compile-time metadata to deny raw memory access.

    raw access for legitimate reasons is, as discussed before, e.g. `#define NMSTRCT` `unsafe code here` `#undef NMSTRCT` for disabling safety locally.

- **Pointer arithmetic:**

    not ptr arithmetic per se, but the (flat) array index is accessible as `foo.i` as L-value and can be incremented / decremented / set to a value. notice the () around the static index to force the index feature into existence.
     ```
    m(foo, (1), int);               // parentheses force index feature in foo
    M(foo, malloc, 32);             // allocate memory      
    foo.i++;                        // increment array index
     ```
- **memstruct declaration:** declare a memstruct foo as `m(foo, static_index, data_type)`. if the memory is non-heap, optionally declare + allocate as `m(foo, range, data_type, storage)`. if the 1-D index (or range) is enclosed with (), foo.i as index is added.
    ```
    // int[][1]
    m(bar, 1, long int);

    // char[][2][5]
    m(baz, (2,5), char);

    // multiple memstruct declaration in one line
    typeof(m(,1,int)) foo, bar, baz, bin;

    // true global (declaration only)
    m(foo, (2,3), char, extern);
    m(bar, (2,3), char, extern, __thread);

    // declare and allocate together:
    m(baz, 100, float, static); // static
    m(bin, 12, int, static, __thread); // static & thread_local
    m(bar, (2,3), char, volatile); // true global (declaration + definition)
    static m(foo, 32, int, auto); // static in function i.e. auto scope

    // initiaizer lists can be used, albeit with an awkward memstruct field "dim" reference:
    m(foo, 4, int, auto) = {.dim[0].a = {1,2,3,4}};

    // valid as struct field and other nested types:
    typedef struct {
      m(buffer, 1, char); // memstruct as struct field
      size_t capacity;
      size_t offset;
    } Arena;
    ```
- **memstruct allocation / re-allocation:** heap memory to a memstruct `M(foo, your_allocator_or_reallocator, args...)`. sanity checks (e.g. `if (ptr == NULL)`) are done internally, and need not be repeated by user.
    ```
    /* memstruct supports custom allocators / re-allocators (check API section below) */

    M(foo, malloc, 80);

    M(foo, realloc, &m(foo), 60)

    M(bar, mremap, &m(bar), 48, 44, MREMAP_MAYMOVE)
    ```
    note: alloca also follows the above syntax (see example #13).

- **Metadata** access:
     ```
    foo_type temp = m(foo);         // same as m(foo,0)

    char *temp = &m(foo);           // base addr

    int temp = m((foo));            // index span

    int temp = M(foo);              // memory ID
     ```
- **De**-allocate: double de-allocs are redundant (later elided by compiler). custom de-allocators supported. de-allocation failure check is done internally, and need not be repeated by user.
     ```
    M(foo, free);                   // on-heap memory

    M(foo, munmap);                 // mmapped memory
     ```
    during de-allocation, size is `NULL`-ed (and base addr changed to a safe zone) so that double frees become redundant. NOTE: the user knows the best when to free a memory, but in complex CFGs - or when in doubt - it's advisable to over-use, rather than not, the de-allocators, as redundant frees get anyways **elided by the compiler**, rather than corrupt memory.

- **Loop optimization**: in general, at >O0 memstruct hoists OOB checks and at worst only a (pipelined) cmp op remains for later checks. to strictly force total elision in loops, e.g., change the syntax in `for (int i = 0; i < 50; i++)` to `for (int i = 0; i < m((foo)); i++)` where `m((foo))` = index_span_size, and expression `i < m((foo))` is the strictest OOB check (resulting in elision of within-the-loop checks). further, `m((foo))` is evaluated only once as it calls a `const` attribute function. 

- **MCU implementation**: a) define `MSTRCT_MCU`. b) define `MSTRCT_PRINT()` and `MSTRCT_ALLOC(bytes, i)` macros in your code; leverage `i` in `MSTRCT_ALLOC` to define custom memory areas in .ld for each metadata block, if needed. c) refer `mstrct.h` to match API of these macros. d) make use of memstruct's locks/atomics free multi-threading as discussed below.

- **Multithreading:** to share memory use `M((foo, TID))` instead of `M(foo)` used in single-thread contexts. here, `TID` is a `short` representing the destination thread ID (see example 8). `M((foo, TID))` is a `ptr` which on the thread side is utilized as `M((ptr))` to set thread ID (or, set manually as `M() = n`, see API ref) and as `m((ptr, i, array_type))` for accessing the shared memory as read-only.

>> *note*: in a thread, a naive access `m(bar, idx)` where bar is a global or static (and not thread local) memstruct - results in a **read-only** access. this completes the single-writer + shared-read framework. additionally, in case read-write access to a shared memory is needed, `#define MSTRCTM` makes `m((ptr, i, array_type))` into read-write access to the shared memory. *note*: wrapping such code with mutexes/locks etc is user's resposobility as memstruct's thread safety guarantee is upto memstruct's thread-safety model only.

## API reference

- `M()`/`m()` **macro:**
    ```
    // SET the current thread ID:
    M():
        M() = n; sets the current thread ID as a short int n.
    note:
        a) the main thread ID is immutable (=0) and can't be changed.
        b) thread ID can be set only once in a thread, else duplicated declaration error ensues.
        b) thread's ID is also set with M(ptr), see its API ref.

    // SHARE ID as L-value
    M(foo):
        foo = memstruct name
        returns: an int sized unsigned number
    note:
        a) this applies to single-threaded sharing, for multi-threaded sharing see M((foo, TID)) API.


    // SET the current thread ID:
    M((ptr)):
        M((ptr)); sets the current thread ID as encoded in ptr (a void *)
    note:
        a) ptr is a void * received from the parent thread, and generated using API M((foo, TID)).
        b) thread ID can be set only once in a thread, else duplicated declaration error ensues.


    // SHARE inter-thread data: 
    M((foo, TID)):
        foo = memstruct name whose memory is being shared
        TID = short-int sized thread ID with which data is being shared
        returns: a void* ptr coded with foo ID & thread ID
    note:
        a) this applies to multi-threaded sharing, for single-threaded see M(foo) API.
        b) returned ptr is used to fetch inter-thread data (see API m((ptr, index, array_type))).
 

    // DE-ALLOCATION
    M(foo, de_allocator):
        foo = memstruct name
        de_allocator = name of the de-allocator, e.g. free, munmap, etc.
    note:
        a) any custom de-allocator matching the API of either free(...) or munmap(...) is supported
        b) the operation is idempotent: multiple de-allocations are redundant.
        c) the macro performs sanity check; user doesn't need to do it. 


    // ALLOCATION/ RE-ALLOCATION on-heap: 
    M(foo, allocator_or_reallocator, args...):
        foo = memstruct name
    note:
        a) the macro performs sanity check; user doesn't need to do it. 
        b) custom allocators and re-allocators are supported. the only criterion is
            that an allocator must take 1, 3 or 6 args whereas a re-allocator must 2, 4 or 5.
        c) calloc version that takes 1 arg is therefore allowed, not the one that takes 2.


    // DECLARATION & ALLOCATION of thread_local memstruct on function-scope, static, or global segment:
    m(foo, range, data_type, storage_class, thread):
    note:
        a) thread is a keyword such as __thread, _Thread_local etc.
        b) the rest of the API follows the API below.

    // DECLARATION & ALLOCATION on stack, static, or global segment:
    m(foo, range, data_type, storage_class):
        foo = memstruct name
        range = numbers of elements 
        data_type = type of elements
        storage (keyword) = static / auto / extern / volatile respectively for static, stack, extern (declaration) & global storage.
    note:
        a) this syntax both declares and allocates foo.
        b) to declare and allocate static memory at function scope, use the following syntax:
            static m(foo, range, data_type, auto).
        c) static memories at global scope, however, follow the standard template:
            m(foo, range, data_type, static).
        d) keyword extern is for global scope declaration only (across TUs).
        e) keyword volatile is for global scope declaration and definition.
        f) keyword auto is for function scope only.
        g) the resulting memstruct isn't standalone: the memory is one of its fields. the rest
            of memstruct behavior, and the API, remains same. see memstruct layout reference.


    // DECLARATION of standalone memstructs: 
    m(foo, static_index, data_type):
        foo = memstruct name
        static_index = static index in the format of plain number or a set of no's in () e.g. (2,4,3) 
        data_type = type of elements, e.g. int etc
    note:
        a) the static index can be multi-dimensional, but the corresponding
            dynamic index is a single number implicitly deduced from the total
            size divided by the static size.
        b) usually arrays are 1-D. in such cases let the static index be 1.
        c) the type qualifiers e.g. *const, *restrict, *atomic and *volatile
            have been deemed unnecessary and not considered in the API. the
            reason is: a memstruct isn't a named access to a memory and the
            accesses are already direct and optimized.


    // GET 1-D data, as L-value
    m(foo, i): 
        foo = memstruct name
        i = sole index


    // GET multi-dim data, as L-value
    m(foo, (i, j, k,...)): 
        foo = memstruct name
        i, j, k,... = dynamic and/or static indexes


    // GET the first element as L value:
    m(foo):
        foo = memstruct name
    note: this is same as m(foo,0).


    // GET span as R-value
    m((foo)):
        foo = memstruct name
        returns: a ptr sized signed integer


    // GET span as R-value in a different thread
    m((ptr, type)):
        ptr = void* shared through API: M((foo, TID))
        type is the element type
        returns: a ptr sized signed integer


    // GET inter-thread data:
    m((ptr, index, array_type)):
        ptr = ptr received from source thread (through m(foo,auto,TID) syntax; see API ref)
        array_type = type of array to interpret data with, e.g. int[] for an array of ints
    note:
        a) by default this is a read-only access.
        b) to enable read-write access, define macro (locally or globally): #define MSTRCTM.
        c) read-write access is forced as above; protect critical section (user's responsibility) with locks etc.
 
    // GET errno:
    m():
        returns the current error number (int, thread safe).
        list (err strings and errnos):
          "BAD" (ILLEGAL_ACCESS) ........................ 1
          "OOB" (BOUNDS_CHECK_FAIL) ..................... 2
          "ALLOC_FAIL" .................................. 3
          "DE_ALLOC_FAIL" ............................... 4
          "META_OVF" (METADATA_OVERFLOW)................. 5
          "TID_OVF" (THREAD_ID_OVERFLOW)................. 6
    note: m() returns errno if non-zero, else returns from the above table.
    ```

- **memstruct:**
    ```
    // memstruct layout

        union {typeof(__builtin_choose_expr(has_paren, (mstrct_utwice)0, (mstrct_unit)0)) _ID; struct {mstrct_unit _id;   \
          typeof(__builtin_choose_expr(has_paren && (arg_count == 1), (mstrct_unit)0, (struct {}){})) i;   \
          /* typ[0] */ typeof(type) * typ[0] __attribute__((packed)); \
          /* lin[0] */ struct {char a[line];} lin[0];   \
          /* glo[0] */ struct {char a[is_global];} glo[0];   \
          /* arr[?] */ struct {typeof(type) a index;} arr[has_arr];  \
          /* dim[0] */ struct {char b; char a empty index [1];} dim[0];  \
        };}

    // field description:

        foo._ID: union field used in clobbering foo._id & foo.i together during ID sharing
        foo._id: metadata ID
        foo.i: current array index (suports index arithmetic)
        typeof(foo.typ[0]): pointer type
        sizeof(foo.lin[0]): line number where foo was declared
        sizeof(foo.glo[0]): tells if the array is a global (TLS is considered 'local')
        typeof(foo.arr[0].a): holds (optionally) memory
        a) sizeof(foo.dim[0].b): tells if the array size is fixed;
        b) typeof(foo.dim[0].a): holds geometry of - static indexes [index] and (optionally) dynamic index []

    // GET current index
    foo.i 
        foo = memstruct name
        i = field in foo containiing current int index
    note:
        current index is available only for 1-D arrays defined using index within (), e.g. m(foo, (5), int) etc.
    ```

##  Troubleshooting

- I disabled checks with `#define NMSTRCT` but the metadata is still getting stored in the heap arena

    feature, not bug: the metadata layer is a memory trade-off to keep performance on par with raw C while ensuring memory safety.

- Memstruct is catching all the bugs but the program isn't panicking

    this is a feature at hardening level 0 (default): after generating the error message the program continues with default "safe" values. you may set the hardening level to HARD (`#define MSTRCT_HARD`) to cause segfault at the site after error print. 

    at the default level, the line number of the declaration site of the erring memstruct (not the erring site itself) is printed. to print the line number of the erring site set the level to SOFT (`#define MSTRCT_SOFT`). HARD, on the other hand, prints 0 for the line number (and `BAD` irrespective of error) but since it segfaults at the error site, the line number can be recovered in post-analysis. HARD generates the least binary footprint (for the unhappy path; good for prod), followed by the default level and then SOFT (which is well suited for development phase). the default level is the sweet spot, and caters to fail-safe design (no panics; + has the thread-safe errno `m()` to handle error if needed).

- How to check what `m(...)` and `M(...)` macro abstractions are expanding into?
    
    the most convenient method is to expand the macro locally in your code editor itself. currently, clangd LSP works fine. or, more conventionally, pre-compile with -E flag into expanded source.

- Memstruct is good at denying raw accesses to its own memories. but how to know (quickly) if raw accesses have been used for memories unrelated to memstruct in a project?

    search `[` or `]` in your editor to quickly find if `[]`-idiom is used. in fact, `m(...)` & `M(...)` symbols are meant to eliminate `[` & `]`, and therefore in a memstruct conforming file no `[]` should be found. further, raw dereferences directly on memstructs, or punning, generates compile time error (gcc only).

- Under which (rare) scenarios safety can be by-passed (via flags)?
    
    a) (profile first) edge cases where raw accesses, as compared to spatially safe accesses, are gainfully faster. b) (low level) large number of sub-allocations that must suppress temporal safety (wrap sub-allocations with `#define/undef NMSTRCT`) to avoid individual de-allocs (prefer dummy de-allocs though, see example #9). c) (design) temporal safety suppression (wrap allocations with `#define/undef NMSTRCT`) to let OS reclaim the memory. d) (compile flag) program wide safety supression in production release (but remember, memstruct inserts safety checks where needed).

- Can memstruct work together with legacy code?    

    while the criterion regarding which legacy codes are allowed to work with memstruct is very liberal, it is still very precise:

    "any legacy code (not an allocator / de-allocator / re-allocator) that modifies the size or base address of a *shared* memory -- **is considered unsafe**."

    with the above criterion accounted for, empirically proven safety of legacy C code is acknowledged and no re-writes are necessary (simply share `&m(foo)` & `m((foo))`). however, if one were authoring a `C` library today, one may use `M(foo)` (and `M((foo, TID))` in multi-threading) to safely share memory while also having freedom to modify base address and size.

    also note that `&m(foo)` is constrained by the library to only allow access to one element (existing at the address), and naive sharing with legacy code will generate compile or runtime fault. therefore, share it with indirection: `(void *)&m(foo)` alongwith the span `m((foo))` to affirm that the legacy code is reliable with base addr and span metadata.

    in summary:

    a) large code bases can be furthered with memstruct, or b) greenfield projects with memstruct can work with legacy code.

    there is no contradiction: memory safety is like the *fabric* of space-time: in empirically proven safe C code, the programmer held the fabric together; going forward, memstruct does it on the behalf of programmer.

- How does memstruct deal with Strings?

    memstruct treats strings as `char` arrays (a terminal `\0` isn't necessary), so instead of functions like `strncpy()` the user may directly use `memcpy()`. again, length is immediately available as `m((foo))` metadata, so functions like `strlen()` aren't needed at all and performance is much better too.

    legacy codebases using `string.h` are okay too, if the guidelines in the last FAQ are adhered to.

- How to allocate memory with spatial checks enabled but temporal checks disabled?

    e.g. in arena allocation one may want spatial safety for sub-allocations but not temporal safety as single de-allocation covers whole arena. so, wrap each sub-allocation with e.g. `#define NMSTRCT` and `#undef NMSTRCT` or even better devise a dummy de-allocator for sub-allocation (see example #9).

- Does memstruct re-use memory IDs or is it just monotonically increasing?
    
    memstruct reuses IDs for on-stack memories; for heap, static and global located memories, fresh IDs are issued. as discussed before, every 1024th ID is printed so that an ever increasing ID count tells upon unsafe program design.

- When is the LTS release?

    one may use the latest mstrct.h (always passes the test suite!) directly. the test coverage is complete. however, memstruct is being 'slowburner' evaluated in an actual ongoing project against potential edge cases. GitHub release will follow this phase.


    NOTE: as memstruct is being used in a real world project, upkeep for memstruct project itself is guaranteed.

- I found what seems to be a bug/deficiency in memstruct

    feel encouraged to raise an issue in the repo, and if possible a merge request as contributor!

- I need to use the library for a closed source work at our company

    one may contact the author for separate licensing, or, consider sponsoring.

## Contributing guidelines

### How to help

- Fix bugs, typos, or improve tests.
- Clarify or expand documentation.
- Keep changes small and focused; for big changes, open an issue first to discuss.

### Code style

- Follow the existing C style (indentation, braces, naming).
- Keep pull requests small and easy to review.

### Pull request workflow

1. Fork the repo and create a branch:
   ```bash
   git checkout -b fix/foo-bug
   ```
2. Issues:
Search existing issues before opening a new one.

3. When reporting bugs, include commands, versions, and a minimal example.

4. Vibe coding: good luck.

5. License:
By contributing, you agree your code will be distributed under the project’s license (see  [LICENSE](../LICENSE)).

![memstruct banner](../banner.svg)
