#define TOKS_FRESH_IN_ONE_OBJECT 1
/* All pieces in a K5 batch use the cache order established at entry. The
 * regular kernel handles warmed batches. The experimental kernels defer the
 * dynamic-cache address until both static buckets have missed. */
#include "asm.h"
#include "layout.h"

FUNC toks_k5_encode_avx2
        LEAF
        mov     rax, qword ptr [ARG1 + K5_HITS_STATIC]
        add     rax, qword ptr [ARG1 + K5_HITS_CACHE]
        add     rax, qword ptr [ARG1 + K5_MISSES]
        cmp     rax, TOKS_K5_WARM
        jae     1f
#ifndef TOKS_FRESH_IN_ONE_OBJECT
        mov     eax, dword ptr [rip + SYM(study_fresh_dictionary)]
        test    eax, eax
        jz      1f
        cmp     eax, 1
        je      2f
        jmp     SYM(toks_hsw_fresh_short)
#else
        jmp     SYM(toks_hsw_fresh_dictionary)
#endif
1:      jmp     SYM(toks_hsw_regular_dictionary)
#ifndef TOKS_FRESH_IN_ONE_OBJECT
2:      jmp     SYM(toks_hsw_fresh_dictionary)
#endif
ENDFUNC toks_k5_encode_avx2
/* End private assembly routine. */
#undef TOKS_FRESH_IN_ONE_OBJECT
