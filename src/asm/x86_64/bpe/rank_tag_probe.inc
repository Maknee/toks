/* MPROBE receives a 42-bit key in rax. The loader has certified that a
 * low-word match in any visited bucket identifies the complete key. The
 * canonical builder fills occupied lanes before empty lanes. An all-one
 * tag in an empty lane therefore returns NONE only after actual candidates.
 * Clobbers the same caller temporaries as the existing MPROBE. */
        vmovd   xmm1, eax
        vpbroadcastd ymm1, xmm1
        imul    rax, qword ptr [rip + L(fib64)]
        shrx    rdx, rax, r9
        shl     rdx, 6
        add     rdx, r10
        vpcmpeqd ymm2, ymm1, ymmword ptr [rdx]
        vmovmskps edi, ymm2
        test    edi, edi
        jnz     87f
#ifdef TOKS_RANK_TAG_BOUND
        mov     eax, dword ptr [rdx + 60]
#ifdef TOKS_ORDER_KERNEL
        shr     eax, 32 - TOKS_ORDER_POSITION_BITS
#else
        shr     eax, 23                 /* further buckets used by this home */
#endif
        jz      86f
#else
        cmp     dword ptr [rdx + 60], -1
        je      86f
        mov     rax, qword ptr [r15 + TT_MERGE_MAXPROBE]
        dec     rax
        jz      86f
#endif
85:     add     rdx, 64                 /* wrapped prefix follows the table */
        vpcmpeqd ymm2, ymm1, ymmword ptr [rdx]
        vmovmskps edi, ymm2
        test    edi, edi
        jnz     87f
#ifndef TOKS_RANK_TAG_BOUND
        cmp     dword ptr [rdx + 60], -1
        je      86f
#endif
        dec     eax
        jnz     85b
86:     mov     eax, -1
        jmp     88f
87:
        tzcnt   edi, edi
        mov     eax, dword ptr [rdx + rdi*4 + 32]
#ifdef TOKS_RANK_TAG_BOUND
#ifdef TOKS_ORDER_KERNEL
        and     eax, (1 << (32 - TOKS_ORDER_POSITION_BITS)) - 1
#else
        and     eax, 0x7fffff           /* zero = empty, rank+1 = occupied */
#endif
        dec     eax
#endif
88:
