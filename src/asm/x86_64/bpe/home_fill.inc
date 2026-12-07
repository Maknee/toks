.macro HOME_FILL addr,key,value
#if TOKS_HOME_POLICY == 2
        /* Preserve a displaced live answer. An empty or expired home must
         * leave the neighbor alone when the first key in an epoch arrives. */
        cmp     byte ptr [\addr + 15], 0
        je      88f
        mov     rsi, qword ptr [\addr + 24]
        xor     rsi, qword ptr [rsp + S_TWV + 8]
        test    rsi, qword ptr [rip + L(tagmask)]
        jnz     88f
        mov     r10, \addr
        xor     r10, 32
        vmovdqu ymm1, ymmword ptr [\addr]
        vmovdqu ymmword ptr [r10], ymm1
88:
#endif
        vinserti128 ymm4, \key, \value, 1
        vmovdqu ymmword ptr [\addr], ymm4
.endm
