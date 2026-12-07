#define TOKS_OVERFLOW_BY_BUCKET 1
#define TOKS_COMPACT_ANSWER 1
#define WARM_DICTIONARY_FN toks_compact_dictionary
#define TOKS_HOME_POLICY 1
#define TOKS_KEY_MASK
#define TOKS_HOME_REGISTER_TAG
#define TOKS_WARM_FIRST
/* Find a recent answer in one 32-byte slot. */
#include "asm.h"
#include "layout.h"

/* private labels: L-prefixed on mach-o (where .L names are symbols), .L elsewhere */
#if defined(TOKS_FRESH_IN_ONE_OBJECT) && defined(TOKS_MACHO)
#  define L(x) Ldictionary_compact_##x
#elif defined(TOKS_FRESH_IN_ONE_OBJECT)
#  define L(x) .Ldictionary_compact_##x
#elif defined(TOKS_MACHO)
#  define L(x) Ldictionary_compact_##x
#else
#  define L(x) .Ldictionary_compact_##x
#endif

#define HSEED      0x9E3779B9   /* TOKS_HSEED */
#define ID_MASK    0x001FFFFF   /* TOKS_ID_MASK */

#define S_HOME     0            /* 32 bytes: home space for the K6 call (win64) */
#define S_K6       32           /* toks_k6_args, 64 bytes */
#define S_A        96           /* the args pointer */
#define S_WARM     104          /* remaining end bits across K6 */
#define S_ENDE     112          /* next boundary group */
#define S_HS       120          /* hits_static */
#define S_MS       128          /* misses */
#define S_BKT      136          /* the cache line, across the K6 call */
#define S_KEY      144          /* the key (16 bytes), across the K6 call */
#define S_TWV      160          /* 16 bytes: 0, then toks_tag_word(cache_tag) (the val's high half) */
#define S_PACKED_KEY S_KEY
#define S_PACKED_WIDTH S_KEY + 8
#define LOCALS     176

/* Two qwords form each key. Bits 0 and 2 of (mask & (mask >> 1)) report complete keys.
 * tzcnt chooses way 0 if both match. Fall through on a miss. */
#include "home_address.inc"
#include "home_fill.inc"
#include "compact_slot.inc"
.macro WORD_MATCH line
        vpcmpeqq ymm2, ymm1, ymmword ptr [\line]
        vmovmskpd esi, ymm2
        rorx    r10d, esi, 1
        and     esi, r10d
        and     esi, 5
        jz      81f
        tzcnt   esi, esi
        lea     rdx, [\line + rsi*8 + 32]
        jmp     L(shit)
81:
.endm

FUNC WARM_DICTIONARY_FN
        PROLOGUE 6, 0, LOCALS
        mov     r15, ARG0
        mov     rax, ARG1
        mov     qword ptr [rsp + S_A], rax
        mov     r14, qword ptr [rax + K5_TEXT]
        mov     rcx, qword ptr [rax + K5_ENDS]          /* address of the first boundary group */
        mov     qword ptr [rsp + S_ENDE], rcx
        mov     rbx, qword ptr [rax + K5_START]
        mov     r12, qword ptr [rax + K5_OUT]
        mov     rbp, qword ptr [rax + K5_CACHE]
        mov     rcx, qword ptr [rax + K5_WORK]
        mov     qword ptr [rsp + S_K6 + K6_WORK], rcx
        mov     rcx, qword ptr [rax + K5_WORK_BYTES]
        mov     qword ptr [rsp + S_K6 + K6_WORK_BYTES], rcx
        xor     ecx, ecx
        mov     qword ptr [rsp + S_HS], rcx
        mov     qword ptr [rsp + S_MS], rcx
        mov     qword ptr [rsp + S_TWV], rcx
        mov     rcx, qword ptr [rax + K5_CACHE_TAG]     /* toks_tag_word(cache_tag) (layout.h) */
        mov     edx, ecx
        and     edx, 0x7FF
        shl     rdx, 21
        shr     rcx, 11
        and     ecx, 0x7FF
        shl     rcx, 53
        or      rcx, rdx
        mov     qword ptr [rsp + S_TWV + 8], rcx
        cmp     qword ptr [rax + K5_N], 0
        je      L(done)
        mov     qword ptr [rsp + S_WARM], 0
L(reload):
        mov     rax, qword ptr [rsp + S_A]
        mov     r8, qword ptr [rsp + S_WARM]
        mov     r10, qword ptr [rax + K5_CACHE_MASK]
        shl     r10, 6
        or      r10, 32
        mov     qword ptr [rsp + S_HOME + 8], r10
        mov     r10, qword ptr [rax + K5_LEN]
        lea     r10, [r14 + r10 - 16]
        mov     qword ptr [rsp + S_HOME], r10           /* text + len - 16 */
        mov     r11, qword ptr [rax + K5_SIZE]
        vpbroadcastd ymm5, dword ptr [rip + L(idmask)]
#include "home_tag_reload.inc"

        jmp     L(mask_advance)

        .p2align 4
L(loop):
        mov     ecx, r13d                    /* e */
        sub     rcx, rbx                                /* len */
        lea     rsi, [r14 + rbx]                        /* p */
L(compact_piece_ready):
        cmp     rcx, 1
        je      L(one)
        cmp     rcx, 15
        ja      L(k6)
        cmp     rsi, qword ptr [rsp + S_HOME]
        ja      L(tail)
        cmp     ecx, 7
        jbe     L(compact_probe)
/* The normal bounds check guarantees 16 readable bytes here. K5 uses the
 * same padded key in the integer CRC and in the vector equality check. */
        lea     edi, [rcx*8]
        bzhi    rax, qword ptr [rsi], rdi
#if   defined(TOKS_KEY_MASK)
        mov     rdx, qword ptr [rsi + 8]
        and     rdx, qword ptr [r11 + rcx*8]
#else
#error "Select a uniform key constructor"
#endif
        shl     rcx, 56
        or      rdx, rcx
        vmovq   xmm0, rax
        vpinsrq xmm0, xmm0, rdx, 1

L(key):                                                 /* rax lo, rdx hi, xmm0 the key */
        mov     edi, HSEED
        crc32   rdi, rax
        crc32   rdi, rdx                                /* h */
#ifndef TOKS_WARM_FIRST
        vinserti128 ymm1, ymm0, xmm0, 1
#endif
        HOME_ADDRESS qword ptr [rsp + S_HOME + 8]
L(cache):
        test    rbp, rbp
        jz      L(cmiss)
#include "home_slot.inc"
        vpand   xmm2, xmm5, xmm3
        vmovdqu xmmword ptr [r12], xmm2
        vmovd   ecx, xmm3
        shr     ecx, 29
        lea     r12, [r12 + rcx*4]
#include "boundary_mask_next.inc"
L(done):
        mov     rcx, qword ptr [rsp + S_A]
        mov     rax, r12
        sub     rax, qword ptr [rcx + K5_OUT]
        shr     rax, 2
        mov     qword ptr [rcx + K5_N_OUT], rax
        mov     rdx, qword ptr [rsp + S_HS]
        mov     rsi, qword ptr [rsp + S_MS]
        add     qword ptr [rcx + K5_HITS_STATIC], rdx   /* the counters accumulate */
        add     qword ptr [rcx + K5_MISSES], rsi
        mov     rdi, qword ptr [rcx + K5_N]
        sub     rdi, rdx
        sub     rdi, rsi
        add     qword ptr [rcx + K5_HITS_CACHE], rdi
        vzeroupper
        EPILOGUE 6, 0, LOCALS

L(compact_probe):
        COMPACT_LOOKUP

L(one):
        movzx   eax, byte ptr [rsi]
        mov     r10, qword ptr [r15 + TT_BYTE2ID]
        mov     eax, dword ptr [r10 + rax*4]
        mov     dword ptr [r12], eax
        add     r12, 4
        inc     qword ptr [rsp + S_HS]
        jmp     L(next)

L(tail):                                                /* read only [p, p + len), len 0..15 */
        xor     eax, eax
        xor     edx, edx
        cmp     ecx, 8
        jae     31f
        cmp     ecx, 4
        jb      32f
        mov     eax, dword ptr [rsi]                    /* 4..7: two overlapping dwords */
        mov     edi, dword ptr [rsi + rcx - 4]
        lea     edx, [rcx*8 - 32]
        shlx    rdi, rdi, rdx
        or      rax, rdi
        xor     edx, edx
        jmp     34f
32:
        cmp     ecx, 2
        jb      33f
        movzx   eax, word ptr [rsi]                     /* 2..3: two overlapping words */
        movzx   edi, word ptr [rsi + rcx - 2]
        lea     edx, [rcx*8 - 16]
        shlx    rdi, rdi, rdx
        or      rax, rdi
        xor     edx, edx
        jmp     34f
33:
        test    ecx, ecx
        jz      34f
        movzx   eax, byte ptr [rsi]
        jmp     34f
31:
        mov     rax, qword ptr [rsi]                    /* 8..15: bytes [0, 8), then [8, len) out */
        mov     rdx, qword ptr [rsi + rcx - 8]          /* of the 8 bytes ending at p + len */
        shr     rdx, 8
        mov     edi, 15
        sub     edi, ecx
        shl     edi, 3
        shrx    rdx, rdx, rdi
34:
        mov     rdi, rcx
        shl     rdi, 56
        or      rdx, rdi                                /* byte 15 = len */
        vmovq   xmm0, rax
        vpinsrq xmm0, xmm0, rdx, 1
        jmp     L(key)

L(cmiss):
#ifdef TOKS_WARM_FIRST
        vinserti128 ymm1, ymm0, xmm0, 1
#endif
L(words):                                               /* rdi h, ymm1 the key twice, xmm0 the key, rax the cache line */
        mov     rdx, qword ptr [r15 + TT_WORDS]
        test    rdx, rdx
        jz      L(smiss)
        mov     ecx, edi
        and     rcx, qword ptr [r15 + TT_WORDS_MASK]
        shl     rcx, 6
        add     rcx, rdx                                /* words line h */
        WORD_MATCH rcx
#include "word_overflow.inc"
        rorx    ecx, edi, 16
        and     rcx, qword ptr [r15 + TT_WORDS_MASK]
        shl     rcx, 6
        add     rcx, qword ptr [r15 + TT_WORDS]
        WORD_MATCH rcx
L(smiss):
        jmp     L(k6)
L(shit):                                                /* rdx: the static entry's value */
        vmovdqu xmm3, xmmword ptr [rdx]
        vpand   xmm2, xmm5, xmm3                        /* its ids, straight to out */
        vmovdqu xmmword ptr [r12], xmm2
        mov     edx, dword ptr [rdx]
        shr     edx, 29
        lea     r12, [r12 + rdx*4]
        inc     qword ptr [rsp + S_HS]
        test    rbp, rbp
        jz      L(next)
#include "k5_static_fill.inc"
        COMPACT_FILL rax,al,xmm0,xmm3,edx,L(next)
        HOME_FILL rax,ymm0,xmm3
        jmp     L(next)

L(k6):                                                  /* rax the cache line, xmm0 the key (len <= 15) */
        mov     qword ptr [rsp + S_BKT], rax
        vmovdqu xmmword ptr [rsp + S_KEY], xmm0
        mov     ecx, r13d
        sub     rcx, rbx                                /* len */
        lea     rsi, [r14 + rbx]
        mov     qword ptr [rsp + S_K6 + K6_PIECE], rsi
        mov     qword ptr [rsp + S_K6 + K6_LEN], rcx
        mov     qword ptr [rsp + S_K6 + K6_OUT], r12
        mov     qword ptr [rsp + S_WARM], r8
        mov     ebx, r9d                                /* carry the block base across K6 */
        mov     ARG0, r15
        lea     ARG1, [rsp + S_K6]
        mov     rax, qword ptr [rsp + S_A]
        mov     ARG2, qword ptr [rax + K5_LCACHE]       /* K6, or the long cache in front of it (k5_long.c) */
        call    SYM(toks_k5_long_avx2)
        inc     qword ptr [rsp + S_MS]
        test    rbp, rbp
        jz      51f
        cmp     rax, 4
        ja      51f
        mov     rcx, qword ptr [rsp + S_K6 + K6_LEN]
        cmp     rcx, 15
        ja      51f
        mov     rdx, qword ptr [rsp + S_BKT]
        lea     rcx, [rip + L(packtab)]
        mov     rdi, rax
        shl     rdi, 5
        vmovdqu xmm2, xmmword ptr [r12]                 /* K6's ids (n <= 4; the rest masked off) */
        vpand   xmm2, xmm2, xmmword ptr [rcx + rdi]
        vpor    xmm2, xmm2, xmmword ptr [rcx + rdi + 16]
        vpor    xmm2, xmm2, xmmword ptr [rsp + S_TWV]   /* the tag in ids[2] / ids[3] */
        vmovdqu xmm3, xmmword ptr [rsp + S_KEY]
        COMPACT_FILL rdx,dl,xmm3,xmm2,eax,51f
        HOME_FILL rdx,ymm3,xmm2
51:
        lea     r12, [r12 + rax*4]
        mov     r9d, ebx
        mov     ebx, r13d
        jmp     L(reload)
ENDFUNC WARM_DICTIONARY_FN

/* key table row len (32 bytes): lo mask, hi mask, 0, len << 56 */
.macro KEYROW n
  .if \n >= 8
        .quad   -1
        .quad   (1 << (8 * (\n - 8))) - 1
  .else
        .quad   (1 << (8 * \n)) - 1
        .quad   0
  .endif
        .quad   0
        .quad   \n << 56
.endm

/* pack table row n (32 bytes): ID_MASK in the lanes below n, then n << 29 in lane 0 */
.macro PACKLANE n, k
  .if \k < \n
        .long   ID_MASK
  .else
        .long   0
  .endif
.endm
.macro PACKROW n
        PACKLANE \n, 0
        PACKLANE \n, 1
        PACKLANE \n, 2
        PACKLANE \n, 3
        .long   \n << 29, 0, 0, 0
.endm

        RODATA
        .p2align 5
#include "warm_uniform_rows.inc"
L(keytab):
        KEYROW 0
        KEYROW 1
        KEYROW 2
        KEYROW 3
        KEYROW 4
        KEYROW 5
        KEYROW 6
        KEYROW 7
        KEYROW 8
        KEYROW 9
        KEYROW 10
        KEYROW 11
        KEYROW 12
        KEYROW 13
        KEYROW 14
        KEYROW 15
L(packtab):
        PACKROW 0
        PACKROW 1
        PACKROW 2
        PACKROW 3
        PACKROW 4
L(idmask):
        .long   ID_MASK
        .p2align 3
L(tagmask):
        .quad   0xFFE00000FFE00000                      /* TOKS_TAG_MASK64 */
        .p2align 5
L(slot_predicate):
        .quad -1, -1, 0, 0xFFE00000FFE00000
        TEXT
/* End private assembly routine. */
#undef HSEED
#undef ID_MASK
#undef L
#undef LOCALS
#undef S_A
#undef S_BKT
#undef S_ENDE
#undef S_HOME
#undef S_HS
#undef S_K6
#undef S_KEY
#undef S_MS
#undef S_PACKED_KEY
#undef S_PACKED_WIDTH
#undef S_TWV
#undef S_WARM
#undef TOKS_COMPACT_ANSWER
#undef TOKS_HOME_POLICY
#undef TOKS_HOME_REGISTER_TAG
#undef TOKS_KEY_MASK
#undef TOKS_OVERFLOW_BY_BUCKET
#undef TOKS_WARM_FIRST
#undef WARM_DICTIONARY_FN
        .purgem COMPACT_ADDRESS
        .purgem COMPACT_ANSWER_READ
        .purgem COMPACT_ANSWER_STORE
        .purgem COMPACT_FILL
        .purgem COMPACT_LOOKUP
        .purgem HOME_ADDRESS
        .purgem HOME_FILL
        .purgem KEYROW
        .purgem PACKLANE
        .purgem PACKROW
        .purgem WORD_MATCH
