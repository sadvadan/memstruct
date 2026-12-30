/*^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
 *  Copyright(C) 2026 @sadvadan (github.com/sadvadan)
 *
 *  memstruct v1.0.0
 *  "Zero Cost Abstraction"         -std=gnu99 & onws
 *
 * SUMMARY ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
 *
 *  Single header library for 8-64 bit CPUs, covering
 *  memory & thread safety through m()/M() macro API.
 *  Uses compile & runtime optimizations and hoisting
 *  to check OOB/UAF/NULL-deref/double-free and leaks
 *
 * errcodes & errnos ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
 *
 *  "BAD" (ILLEGAL_ACCESS) ........................ 1
 *  "OOB" (BOUNDS_CHECK_FAIL) ..................... 2
 *  "ALLOC_FAIL" .................................. 3
 *  "DE_ALLOC_FAIL" ............................... 4
 *  "META_OVF" (METADATA_OVERFLOW)................. 5
 *  "TID_OVF" (THREAD_ID_OVERFLOW)................. 6
 *
 * flags ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
 *
 *  MSTRCT_MCU                        enable MCU mode
 *  MSTRCTM                       allow locks/atomics
 *  NMSTRCT                     disable memory safety
 *  MSTRCT_SOFT                print err_site line_no
 *  MSTRCT_HARD                segfault at error site
 *
 * MCU APIs ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
 *
 *  MSTRCT_PRINT                          print macro
 *  MSTRCT_PRINT_FMT              print format string
 *  MSTRCT_ALLOC                block allocator macro
 *
 * literals ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
 *
 *  MSTRCT_BLOCK  reference metadata size (KiB units)
 *  MSTRCT_TNO (>=0)   no of multithreads (over main)
 *
 * limitations ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
 *
 *  currently not supported: harvard arch, big endian
 ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^*/

#ifndef MSTRCT_H
#define MSTRCT_H

#define MSTRCT_VER_MAJOR                  1
#define MSTRCT_VER_MINOR                  00
#define MSTRCT_VER_PATCH                  000
#define MSTRCT_DEF2(a,b)                  a##b
#define MSTRCT_CAT2(a,b)                  MSTRCT_DEF2(a,b)
#define MSTRCT_CAT3(a,b,c)                MSTRCT_CAT2(a, MSTRCT_CAT2(b,c))

#define _MSTRCT_auto                      0
#define _MSTRCT_static                    1,1
#define _MSTRCT_extern                    1,1,2
#define _MSTRCT_volatile                  1,1,1,3

#define MSTRCT_IDX1(i)                    [i]
#define MSTRCT_IDX2(i,j)                  [i][j]
#define MSTRCT_IDX3(i,j,k)                [i][j][k]
#define MSTRCT_IDX4(i,j,k,l)              [i][j][k][l]
#define MSTRCT_IDX5(i,j,k,l,m)            [i][j][k][l][m]
#define MSTRCT_IDX6(i,j,k,l,m,n)          [i][j][k][l][m][n]
#define MSTRCT_IDX7(i,j,k,l,m,n,o)        [i][j][k][l][m][n][o]
#define MSTRCT_IDX8(i,j,k,l,m,n,o,p)      [i][j][k][l][m][n][o][p]
#define MSTRCT_IDX9(i,j,k,l,m,n,o,p,q)    [i][j][k][l][m][n][o][p][q]
#define MSTRCT_IDX10(i,j,k,l,m,n,o,p,q,r) [i][j][k][l][m][n][o][p][q][r]

#define MSTRCT_DUMMY(...)
#define MSTRCT_PARSE_0                    1
#define MSTRCT_PARSE_1                    0

#define m(...)                            MSTRCT_CAT2(MSTRCT_$, MSTRCT_ARG_COUNT(__VA_ARGS__))(__VA_ARGS__)
#define M(...)                            MSTRCT_CAT2(MSTRCT_$$, MSTRCT_ARG_COUNT(__VA_ARGS__))(__VA_ARGS__)
#define MSTRCT_INDEX(...)                 MSTRCT_CAT2(MSTRCT_IDX, MSTRCT_ARG_COUNT(__VA_ARGS__)) (__VA_ARGS__)
#define MSTRCT_PAREN(i)                   MSTRCT_CAT2(MSTRCT_PARSE_, MSTRCT_ARG_COUNT(MSTRCT_DUMMY i))
#define MSTRCT_SUB(i, j)                  MSTRCT_CAT2(MSTRCT_SUB, MSTRCT_PAREN(i))(i, j)
#define MSTRCT_SUB0(i, j)                 [__builtin_choose_expr(sizeof(j), j, 0) + i] // j = single_index_offset or {}
#define MSTRCT_SUB1(i, j)                 MSTRCT_INDEX i

#define MSTRCT_QUAL(arg)                  MSTRCT_CAT2(MSTRCT_QUAL, MSTRCT_ARG_COUNT(MSTRCT_DUMMY arg))(arg)
#define MSTRCT_QUAL1(arg)                 MSTRCT_DO(_MSTRCT_##arg)
#define MSTRCT_QUAL0(arg)                 0

#define MSTRCT_ARGCOUNT(a)                MSTRCT_CAT2(MSTRCT_ARGCOUNT_, MSTRCT_ARG_COUNT(MSTRCT_DUMMY a))(a) // arg_count((args))
#define MSTRCT_ARGCOUNT_0(a)              MSTRCT_ARG_COUNT a
#define MSTRCT_ARGCOUNT_1(a)              1
#define MSTRCT_ARG_COUNT(...)             MSTRCT(10 __VA_OPT__(,) ##__VA_ARGS__, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0) // arg_count(args)
#define MSTRCT_DO(...)                    MSTRCT_ARG6(__VA_ARGS__, 4, 3, 2, 1, 0)
#define MSTRCT_ARG6(a,b,c,d,e,f,...)      f
#define MSTRCT(a,b,c,d,e,f,g,h,i,j,k,...) k

#define MSTRCT_PRAG0                      _Pragma("GCC diagnostic pop")
#define MSTRCT_PRAG1                      _Pragma("GCC diagnostic push") _Pragma("GCC diagnostic ignored \"-Warray-bounds\"")
#define MSTRCT_PRAG2                      _Pragma("GCC diagnostic push") _Pragma("GCC diagnostic ignored \"-Wattributes\"")   \
                                          _Pragma("GCC diagnostic ignored \"-Wunused-local-typedefs\"")  \
                                          _Pragma("GCC diagnostic ignored \"-Woverride-init\"")

#define MSTRCT_CHK                        MSTRCT_ARG_COUNT(NMSTRCT)
#define MSTRCT_TID                        (__builtin_choose_expr(sizeof(mstrct_tid), mstrct_tid, (char)0))

#define MSTRCT_LIN(name)                  MSTRCT_CAT3(MSTRCT_L,MSTRCT_ARG_COUNT(MSTRCT_SOFT),MSTRCT_ARG_COUNT(MSTRCT_HARD))(name)
#define MSTRCT_L01(name)                  __LINE__
#define MSTRCT_L11(name)                  ((mstrct_unit)sizeof(name.lin[0]))
#define MSTRCT_L10(name)                  0

#define MSTRCT_IS_ID(id)                  MSTRCT_CAT2(MSTRCT_ISID, MSTRCT_ARG_COUNT(MSTRCT_HARD))(id)
#define MSTRCT_ISID0(id)                  0
#define MSTRCT_ISID1(id)                  (id)

#define MSTRCT_STEP                       (MSTRCT_CHK ? (1 + sizeof(mstrct_utwice) / sizeof(mstrct_usize)) : 2)
#define MSTRCT_SHIFT                      (8*(sizeof(mstrct_utwice) - sizeof(mstrct_unit) - sizeof(mstrct_uhalf)  \
                                          * MSTRCT_ARG_COUNT(MSTRCT_MCU)))

#define MSTRCT_SIZE(word)                 ((((mstrct_utwice)(word)) << MSTRCT_SHIFT) >> MSTRCT_SHIFT)
#define MSTRCT_TSIZ(name)                 ((mstrct_unit)sizeof(*(name.typ[0])))
#define MSTRCT_FLAT(typ, j, i)            ((mstrct_size)(&((*(typeof(typ) *)0) MSTRCT_SUB(i, j)[0])))

#if defined(MSTRCT_MCU)
  #define MSTRCT_BLOCK                    1 // 1 KiB
  typedef unsigned int mstrct_usize;      typedef signed int mstrct_size; // 8,16,32b :: 2,2,4 B
#else
  #include <stdio.h>
  #include <stdlib.h>
  #define MSTRCT_PRINT                    printf
  #define MSTRCT_ALLOC(byte, i)           malloc(byte)   // i is for MCU
  #define MSTRCT_BLOCK                    (10 * 1024)    // 10 MiB
  typedef unsigned long mstrct_usize;     typedef signed long mstrct_size; // 64b :: 8B
#endif

#ifndef __clang__
#pragma GCC diagnostic ignored            "-Wstringop-overflow" // _/\_
#else
#pragma clang diagnostic ignored          "-Wtypedef-redefinition"
#endif

#ifndef MSTRCT_PRINT_FMT
  #define MSTRCT_PRINT_FMT                "M_%s/%s/%d\n"
#endif

#ifndef MSTRCT_TNO
  #define MSTRCT_TNO                      0
#endif

#ifndef errno
  #define errno                           0
#endif

// containers
typedef unsigned int mstrct_unit; // 8,16,32,64b :: 2,2,4,4 B
typedef typeof(__builtin_choose_expr(sizeof(mstrct_unit) > 2, (unsigned short)0, (unsigned char)0)) mstrct_uhalf;
typedef typeof(__builtin_choose_expr(sizeof(mstrct_unit) > 2, (unsigned long long)0, (unsigned long)0)) mstrct_utwice;

__attribute__((common)) mstrct_usize *mstrctfixed[MSTRCT_TNO + 1]; __attribute__((common)) char mstrcterrno[MSTRCT_TNO + 1];
__attribute__((common)) mstrct_unit mstrctbox[MSTRCT_TNO + 1]; static mstrct_usize *restrict *restrict mstrct_fixed = mstrctfixed;
__attribute__((common)) mstrct_unit mstrctx[MSTRCT_TNO + 1], mstrcty[MSTRCT_TNO + 1];

typedef union {mstrct_uhalf id; mstrct_uhalf tid;} mstrct_pass;
typedef struct __attribute__((packed)) {mstrct_uhalf tid; mstrct_unit id;} mstrct_pack;

struct mstrct_arc {}; typedef struct mstrct_arc mstrct_arc; static struct {} mstrct_tid; 
#define MSTRCT_ARC (!__builtin_types_compatible_p(typeof((mstrct_arc *)0), typeof((struct mstrct_arc *)0)))

_Static_assert(sizeof(void(*)(void)) == sizeof(void*), "M_ERR: code & data ptrs must be same size!"); // no harvard

// memstruct
#define MSTRCT_T(type, index, arg_count, line, has_paren, has_arr, is_global, empty)   \
{/* _ID=_id+i */ typeof(__builtin_choose_expr(has_paren && (arg_count == 1), (mstrct_utwice)0, (mstrct_unit)0)) _ID; \
  struct {  \
    /* _id    */ typeof(__builtin_choose_expr((is_global > 1), (volatile const mstrct_unit)0, (mstrct_unit)0)) _id;   \
    /* i      */ typeof(__builtin_choose_expr(has_paren && (arg_count == 1), (mstrct_unit)0, (struct {}){})) i;   \
    /* typ[0] */ typeof(type) * typ[0] __attribute__((packed));   /* lin[0] */ struct {char a[line];} lin[0];   \
    /* glo[0] */ struct {char a[!(!is_global)];} glo[0];              /* arr[?] */ struct {typeof(type) a index;} arr[has_arr]; \
    /* dim[0] */ struct {  \
    char b[__builtin_choose_expr(__builtin_constant_p(sizeof(char index)) && has_arr, 2, 1)]; char a empty index [1];} dim[0]; \
  }; \
}

__attribute__((alloc_size(1), noinline, unused, const)) static char*
mstrct_base(mstrct_unit siz, mstrct_unit offset, char var, mstrct_uhalf tid) {
  (void)siz; asm volatile (" " : "+m" (var)); return (char *)(*((mstrct_fixed[tid]) + offset));
}

__attribute__((always_inline)) static inline char*
mstrct_addr(mstrct_unit offset, mstrct_uhalf tid) {return (char *)(*((mstrct_fixed[tid]) + offset));}

static inline mstrct_usize
mstrct_byte(mstrct_unit offset, mstrct_uhalf tid) {
  if (offset >= mstrcty[tid]) {return *((mstrct_fixed[tid]) + offset + 1);}
  else {return MSTRCT_SIZE(*(mstrct_utwice *)((mstrct_fixed[tid]) + offset + 1));}
}

__attribute__((noinline, unused, const)) static mstrct_size
mstrct_span(mstrct_unit tsiz, mstrct_unit offset, char var, mstrct_uhalf tid) {
  asm volatile (" " : "+m" (var)); return mstrct_byte(offset, tid) / tsiz;
}

__attribute__((always_inline)) static inline char
mstrct_reset(mstrct_unit offset, mstrct_uhalf tid) {return (char)(*((mstrct_fixed[tid]) + offset + 1));}

__attribute__((cold)) static inline void
mstrct_error(const char *ops, const char err_no, const mstrct_unit line, mstrct_uhalf tid) {
  MSTRCT_PRINT(MSTRCT_PRINT_FMT, ops, __BASE_FILE__, line); char dummy = 0; asm volatile (" " : "+m" (dummy));
  if (MSTRCT_ARG_COUNT(MSTRCT_HARD) == 0 && /* obscure trap */dummy == 0) {__builtin_trap();} else {mstrcterrno[tid] = err_no;}
}

__attribute__((cold)) static inline mstrct_size
mstrct_bounds_error(mstrct_unit _d, mstrct_unit line, mstrct_uhalf tid) {
  if (mstrct_byte(_d, tid) == 0) {mstrct_error("BAD", 1, line, tid);} else {mstrct_error("OOB", 2, line, tid);}; return 0;
}

__attribute__((hot)) static inline mstrct_size
mstrct_check(mstrct_unit id, mstrct_unit type_size, mstrct_unit line, mstrct_size index, mstrct_uhalf tid) {
  if (__builtin_expect(((mstrct_usize)mstrct_span(type_size, id, mstrct_reset(id, tid), tid) > (mstrct_usize)index), 1))
  {return index;} else {return mstrct_bounds_error(MSTRCT_IS_ID(id), line, tid);}
}

// prototypes for free() & munmap()                                                                                   
typedef void (*mstrct_free_proto)(void *); typedef int (*mstrct_munmap_proto)(void *, mstrct_usize);

static inline void
mstrct_dealloc_0(void *fun, mstrct_unit id, mstrct_uhalf tid) {
  if (mstrct_byte(id, tid) != 0) {((mstrct_free_proto)fun)(mstrct_addr(id, tid));}
}

static inline void
mstrct_dealloc_1(void *fun, mstrct_unit id, mstrct_unit line, mstrct_uhalf tid) {
  if (mstrct_byte(id, tid) != 0) {
    if (((mstrct_munmap_proto)fun)(mstrct_addr(id, tid), mstrct_byte(id, tid)) == -1) {
      mstrct_error("DEALLOC_FAIL", 4, line, tid);
    }
  }
}

static inline mstrct_unit 
mstrct_alloc(mstrct_uhalf tid, char heap) {
  if ((MSTRCT_ARG_COUNT(MSTRCT_SOFT) == 0) && (mstrctx[tid] & 1023) == 0) {MSTRCT_PRINT(MSTRCT_PRINT_FMT,"","ID",mstrctx[tid]);}
  mstrct_unit ret = 0; if (__builtin_expect(mstrctx[tid] >= mstrcty[tid], 0)) {mstrct_error("META_OVF", 5, 0, tid);}
  if (heap) {ret = mstrctx[tid]; mstrctx[tid] += MSTRCT_STEP;}
  else {mstrcty[tid] -= 2; ret = mstrcty[tid];}
  return ret;
}

static inline mstrct_unit
mstrct_put(void *arr, mstrct_unit exist, mstrct_usize size, mstrct_uhalf tid, mstrct_unit hash) {
  mstrct_unit id; if (!exist) {id = mstrct_alloc(tid, hash);} else id = exist;
  *(void **)((mstrct_fixed[tid]) + id) = arr;
  if (hash) {
    *(typeof(__builtin_choose_expr(MSTRCT_STEP == 2, (mstrct_usize *)0, (mstrct_utwice *)0)))(mstrct_fixed[tid] + id + 1) =
    (mstrct_utwice)size | ((mstrct_utwice)(mstrct_uhalf)hash << (8 * sizeof(mstrct_utwice) - MSTRCT_SHIFT));
  } else *(mstrct_fixed[tid] + id + 1) = size; return id;
}

static inline void
mstrct_set(void *ptr) {
  if (*(mstrct_uhalf *)ptr) {
    mstrct_pack p = *(mstrct_pack *)ptr; mstrct_uhalf tid = p.tid - 1;
    for (mstrct_unit j = mstrcty[tid]; j < p.id; j += 2) {
      *(mstrctfixed[tid] + j + 1) = 0; *(mstrctfixed[tid] + j) = (mstrct_usize)(mstrct_fixed[tid]);
    }
    mstrcty[tid] = p.id;
  }
}

__attribute__((constructor(101))) static inline void
mstrct_init(void) {
  if (mstrctfixed[0] == 0) {void *space;
    for (mstrct_uhalf i = 0; i <= MSTRCT_TNO; i++) {
      if (mstrctbox[i] == 0) mstrctbox[i] = MSTRCT_BLOCK;
      space = MSTRCT_ALLOC(1024 * mstrctbox[i], i); // MCU: use i in .ld to assign custom memory areas
      if (space == 0) {mstrct_error("ALLOC_FAIL", 3, 0, MSTRCT_TID); __builtin_trap();}
      mstrct_fixed[i] = space; mstrctx[i] = 2; *(mstrctfixed[i] + 1) = (1024 * mstrctbox[i]);
      mstrcty[i] = (*(mstrctfixed[i]+1) / sizeof(mstrct_usize));
    }
  } if (mstrct_fixed[0] == 0) {for (mstrct_uhalf i = 0; i <= MSTRCT_TNO; i++) {mstrct_fixed[i] = mstrctfixed[i];}}
}

__attribute__((destructor)) static inline void
mstrct_leak(void) {
  if (MSTRCT_CHK && mstrctfixed[0] != (mstrct_usize *)7) {
    for (mstrct_uhalf i = 0; i <= MSTRCT_TNO; i++) {
      for (mstrct_unit j = 2; j <= mstrctx[i]; j += MSTRCT_STEP) {
        if (*(mstrct_utwice *)(mstrctfixed[i] + j + 1) != 0) {
          mstrct_unit line = (*(mstrct_utwice *)(mstrctfixed[i] + j + 1)) >> (8 * sizeof(mstrct_utwice) - MSTRCT_SHIFT);
          if (line != 0) {MSTRCT_PRINT(MSTRCT_PRINT_FMT, "LEAK", __BASE_FILE__, line);}
        }
      }
    }
  } mstrctfixed[0] = (mstrct_usize *)7;
}

// evil M(...) macros

#define MSTRCT_$$8(name, mmap, ptr, size, prot, flag, fd, ofset)  do {   \
char *mstrctptr = (char*)mmap(ptr, size, prot, flag, fd, ofset);   \
__builtin_memset(&name, 0, sizeof(name)); MSTRCT_HELP(mstrctptr, name._id, size, 0);  \
} while(0)

#define MSTRCT_$$7(name, mremap, old_addr, old_size, new_size, flag, new_addr) do { \
char *mstrctptr = (char *)mremap(old_addr, old_size, new_size, flag, new_addr);  \
MSTRCT_HELP(mstrctptr, name._id, new_size, name._id); \
} while(0)
   
#define MSTRCT_$$6(name, mremap, old_addr, old_size, new_size, flag) do {   \
char *mstrctptr = (char *)mremap(old_addr, old_size, new_size, flag);  \
MSTRCT_HELP(mstrctptr, name._id, new_size, name._id); \
} while(0)

#define MSTRCT_$$5(name, custom, ptr, size, arg) do { /* arena allocators fit here */   \
char *mstrctptr = (char *)custom(ptr, size, arg); __builtin_memset(&name, 0, sizeof(name));   \
MSTRCT_HELP(mstrctptr, name._id, size, 0);  \
} while(0)

#define MSTRCT_$$4(name, realloc, ptr, size) do {   \
char *mstrctptr = (char *)realloc(ptr, size); MSTRCT_HELP(mstrctptr, name._id, size, name._id);  \
} while(0)

#define MSTRCT_$$3(name, alloc, size) do { /* malloc, calloc */   \
char *mstrctptr = (char *)alloc(size); __builtin_memset(&name, 0, sizeof(name));  \
MSTRCT_HELP(mstrctptr, name._id, size, 0);} while(0)

#define MSTRCT_$$2(name, free) do {__builtin_choose_expr((sizeof(free) == 1),   \
(mstrct_dealloc_0(free, (name._id), MSTRCT_TID)), (mstrct_dealloc_1(free, (name._id), __LINE__, MSTRCT_TID))); \
*(mstrct_utwice *)(mstrct_fixed[MSTRCT_TID] + name._id + 1) = 0;  \
*(mstrct_fixed[MSTRCT_TID] + name._id) = (mstrct_usize)(mstrct_fixed[MSTRCT_TID]); \
} while(0)

#define MSTRCT_$$1(arg) MSTRCT_CAT2(MSTRCT_$$1, MSTRCT_PAREN(arg))(arg)

#define MSTRCT_$$10(name) /* ID as L-value */ (*({asm volatile ("":"+m"(*(mstrct_fixed[MSTRCT_TID] + name._id +1))); \
_Static_assert(!(sizeof(name.glo[0].a) && sizeof(mstrct_tid)), "M_ERR: a global cannot be aliased in a thread!"); &(name._ID);}))

#define MSTRCT_$$11(arg) MSTRCT_CAT2(MSTRCT_$$11, MSTRCT_ARGCOUNT(arg)) arg
 
#define MSTRCT_$$111(ptr) mstrct_uhalf mstrct_tid = (mstrct_uhalf)((mstrct_usize)ptr >> 8 * sizeof(mstrct_uhalf));

#define MSTRCT_$$112(name, tid) \
({mstrctbox[MSTRCT_TID] = name._id; (void *)(((mstrct_usize)(tid+1) << 8*sizeof(mstrct_uhalf)) | (mstrct_usize)MSTRCT_TID);})

#define MSTRCT_$$0() mstrct_uhalf mstrct_tid

// evil m(...) macros

#define MSTRCT_$5(name, n, typ, store, thread) MSTRCT_CAT2(MSTRCT_$4, MSTRCT_QUAL(store))(name,n,typ,store __thread,__COUNTER__,0)

#define MSTRCT_$4(name, n, typ, store) MSTRCT_CAT2(MSTRCT_$4, MSTRCT_QUAL(store))(name,n,typ,store,__COUNTER__,MSTRCT_QUAL(store))

#define MSTRCT_$40(name, n, typ, _auto, cnt, glo) \
union MSTRCT_T(typ, MSTRCT_SUB(n, 0), MSTRCT_ARGCOUNT(n), __LINE__, MSTRCT_PAREN(n), 1, glo, ) name; MSTRCT_CLEAN(cnt); \
__builtin_memset(&name, 0, sizeof(name)); name._id = mstrct_put(&(name.arr[0].a), 0, sizeof(name.arr[0].a), MSTRCT_TID, 0)

#define MSTRCT_$41(name, n, typ, _static, cnt, glo) \
static union MSTRCT_T(typ, MSTRCT_SUB(n, 0), MSTRCT_ARGCOUNT(n), __LINE__, MSTRCT_PAREN(n), 1, glo, ) name; \
static inline void __attribute__((constructor(102))) MSTRCT_CAT2(mstrct$, cnt)(void) { \
  __builtin_memset(&name, 0, sizeof(name)); name._id = mstrct_put(&(name.arr[0].a), 0, sizeof(name.arr[0].a), 0, 0);}

#define MSTRCT_$42(name, n, typ, _extern, cnt, glo) extern union name name;

#define MSTRCT_$43(name, n, typ, _volatile, cnt, glo) \
union name MSTRCT_T(typ, MSTRCT_SUB(n, 0), MSTRCT_ARGCOUNT(n), 0, MSTRCT_PAREN(n), 1, glo, ) name; \
static inline void __attribute__((constructor(102))) MSTRCT_CAT2(mstrct$, cnt)(void) { \
  __builtin_memset(&name, 0, sizeof(name)); name._id = mstrct_put(&(name.arr[0].a), 0, sizeof(name.arr[0].a), 0, 0);}

#define MSTRCT_$3(name, n, typ) \
union MSTRCT_T(typ, MSTRCT_SUB(n, 0), MSTRCT_ARGCOUNT(n), __LINE__, MSTRCT_PAREN(n), 0, 0, []) name

#define MSTRCT_$2(name, n) MSTRCT_DATA(name._id,   \
sizeof(name.dim[0].b), MSTRCT_FLAT(name.dim[0].a, name.i, n), name.typ[0], MSTRCT_LIN(name), MSTRCT_TID, sizeof(name.glo[0].a))

#define MSTRCT_$1(arg) MSTRCT_CAT2(MSTRCT_$1, MSTRCT_PAREN(arg))(arg)

#define MSTRCT_$10(name) /* 1st element */ \
(*(typeof(name.typ[0]))mstrct_base(MSTRCT_TSIZ(name), name._id, mstrct_reset(name._id, MSTRCT_TID), MSTRCT_TID))

#define MSTRCT_$11(arg) MSTRCT_CAT2(MSTRCT_$11, MSTRCT_ARGCOUNT(arg)) arg

#define MSTRCT_$111(name) /* span */ mstrct_span(MSTRCT_TSIZ(name), name._id, mstrct_reset(name._id, MSTRCT_TID), MSTRCT_TID)

#define MSTRCT_$112(ptr, typ) /* access span in thread */ mstrct_span(sizeof(typ), (mstrct_unit)(mstrct_usize)ptr, 1, MSTRCT_TID)

#define MSTRCT_$113(ptr, n, typ) /* access element in thread */ MSTRCT_CAT2(MSTRCT_$113, MSTRCT_ARG_COUNT(MSTRCTM))(ptr, n, typ)

#define MSTRCT_$1130(ptr, n, typ) /* thread write access */ MSTRCT_DATA(mstrctbox[(mstrct_uhalf)(mstrct_usize)ptr], 0,  \
MSTRCT_FLAT(typ[1], 0, n), (&((typ){0})[0]), __LINE__, (mstrct_uhalf)(mstrct_usize)ptr, 0)

#define MSTRCT_$1131(ptr, n, typ) /* thread read access */ ({MSTRCT_DATA(mstrctbox[(mstrct_uhalf)(mstrct_usize)ptr], 0,  \
MSTRCT_FLAT(typ[1], 0, n), (&((typ){0})[0]), __LINE__, (mstrct_uhalf)(mstrct_usize)ptr, 0);})

#define MSTRCT_$0() ((errno) ? (errno) : mstrcterrno[MSTRCT_TID])

#define MSTRCT_DATA(id, arr_typ, flat, typ, lin, tid, glo)  \
(*({mstrct_uhalf mstrct_d = (glo && sizeof(mstrct_tid)) ? 0 : tid; mstrct_size mstrct_i = flat; \
__auto_type mstrct_t = __builtin_choose_expr(glo && sizeof(mstrct_tid), (const typeof(*typ) *)0, (typeof(*typ) *)0); \
&(__builtin_choose_expr((__builtin_constant_p(mstrct_i) && arr_typ == 2) || !MSTRCT_CHK, ((typeof(mstrct_t)) mstrct_addr   \
(id,mstrct_d))[mstrct_i], ({(typeof(mstrct_t)) mstrct_base(sizeof(*typ), id, mstrct_reset(id, mstrct_d), mstrct_d); MSTRCT_PRAG1})\
[({mstrct_check(id, sizeof(*typ), lin, mstrct_i, mstrct_d); MSTRCT_PRAG0})]));}))

#define MSTRCT_CLEAN(cnt) struct mstrct_arc; \
MSTRCT_PRAG2 typeof(__builtin_choose_expr(MSTRCT_ARC, (mstrct_pack){}, (mstrct_pass){})) MSTRCT_CAT2(mstrct_clean_, cnt)   \
__attribute__((cleanup(mstrct_set))) = {.id = mstrcty[MSTRCT_TID], .tid = MSTRCT_ARC * (1 + MSTRCT_TID)}; \
typedef struct mstrct_arc mstrct_arc; MSTRCT_PRAG0

#define MSTRCT_HELP(ptr, id, size, key) \
if (ptr == 0 || ptr == ((void *) -1)) {mstrct_error("ALLOC_FAIL", 3, __LINE__, MSTRCT_TID);}   \
mstrct_unit temp = mstrct_put(ptr, key, size, MSTRCT_TID, (MSTRCT_CHK ? __LINE__ : 0)); if (!key) id = temp;  \

#endif
