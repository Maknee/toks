/* The direct table returns at most two 21-bit IDs. K5 may write both
 * output lanes and advances the cursor by the number of live lanes. */
.macro COMPACT_ANSWER_READ
#if TOKS_COMPACT_ANSWER == 4
        /* A key occupies 59 bits. Put the count in the low two bits.
         * An unsigned difference of 0, 1 or 2 requires the exact key. */
        shl     r10, 2
        mov     rcx, qword ptr [rdi]
        sub     rcx, r10
        cmp     rcx, 2
        ja      L(compact_miss)
        mov     rsi, qword ptr [rdi + 8]
        mov     qword ptr [r12], rsi
        lea     r12, [r12 + rcx*4]
#else
        cmp     qword ptr [rdi], r10
        jne     L(compact_miss)
#if TOKS_COMPACT_ANSWER == 1
        /* Public slot format, with separate reads for the count and IDs. */
        movzx   ecx, byte ptr [rdi + 11]
        vmovq   xmm2, qword ptr [rdi + 8]
        vpand   xmm2, xmm5, xmm2
        vmovq   qword ptr [r12], xmm2
        shr     ecx, 5
        lea     r12, [r12 + rcx*4]
#else
        /* ID 1 has a zero high byte when it is live. If it is spare, its
         * high byte holds count - 2. All live IDs can be copied unchanged. */
        mov     rcx, qword ptr [rdi + 8]
        mov     qword ptr [r12], rcx
#if TOKS_COMPACT_ANSWER == 3
        movsx   rcx, byte ptr [rdi + 15]
#else
        sar     rcx, 56
#endif
        lea     r12, [r12 + rcx*4 + 8]
#endif
#endif
.endm

.macro COMPACT_ANSWER_STORE addr,value,count
        /* Row 2 in packtab has the ID mask in both low lanes. Use its
         * constant even on the BPE return path, where xmm5 is volatile. */
        vpand   xmm1, \value, xmmword ptr [rip + L(packtab) + 64]
#if TOKS_COMPACT_ANSWER == 4
        mov     ecx, \count
        lea     r10, [rcx + r10*4]
        mov     qword ptr [\addr - 1], r10
        vmovq   qword ptr [\addr + 7], xmm1
#else
        mov     qword ptr [\addr - 1], r10
        mov     r10d, \count
        sub     r10d, 2
        shl     r10, 56
        vmovq   rcx, xmm1
        or      rcx, r10
        mov     qword ptr [\addr + 7], rcx
#endif
.endm
