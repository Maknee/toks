/* rax is the 32-byte slot selected by bit 31 of the complete CRC. The
 * private bucket is 64-aligned, so toggling bit 5 selects its other slot. */
#ifdef TOKS_HOME_REGISTER_TAG
        /* The upper four lanes of ymm5 hold the cache generation for this batch. */
        vpblendd ymm2, ymm0, ymm5, 0xf0
#else
        vinserti128 ymm2, ymm0, xmmword ptr [rsp + S_TWV], 1
#endif
        vmovdqu ymm3, ymmword ptr [rax]
        vpxor   ymm4, ymm2, ymm3
        vptest  ymm4, ymmword ptr [rip + L(slot_predicate)]
#if TOKS_HOME_POLICY == 2
        jz      L(home_hit)
        mov     rsi, rax
        xor     rsi, 32
        vmovdqu ymm3, ymmword ptr [rsi]
        vpxor   ymm4, ymm2, ymm3
        vptest  ymm4, ymmword ptr [rip + L(slot_predicate)]
#endif
        jnz     L(cmiss)
L(home_hit):
        vextracti128 xmm3, ymm3, 1
