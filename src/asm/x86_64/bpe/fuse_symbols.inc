/* Called after decoding one symbol. edx is its ID, edi is its byte or
 * 0x10000 for a premerged token. xmm0 holds the previous byte or marker.
 * esi is the smallest (priority, position) seen. */
L(fused_symbol):
        mov     dword ptr [r13 + r8*4], edx
        vmovd   eax, xmm0
        vmovd   xmm0, edi
        test    r8, r8
        jz      L(fused_next)
        shl     eax, 8
        or      eax, edi
        cmp     eax, 0x10000
        jae     L(fused_probe)
        mov     rdi, qword ptr [r15 + TT_BYTEPAIR]
        mov     eax, dword ptr [rdi + rax*4]
        jmp     L(fused_rank)
L(fused_probe):
        mov     eax, dword ptr [r13 + r8*4 - 4]
        shl     rax, 21
        or      rax, rdx
        MPROBE
L(fused_rank):
#ifdef TOKS_ORDER_KERNEL
        shl     eax, TOKS_ORDER_POSITION_BITS
#else
        shl     eax, 8
#endif
        lea     edi, [r8 - 1]
        or      eax, edi
        cmp     eax, esi
        cmovb   esi, eax
        mov     dword ptr [rbp + r8*4 - 4], eax
L(fused_next):
        inc     r8
        cmp     rcx, r12
        jb      40b
        mov     r12, r8
        mov     r8d, esi
        mov     rsi, r13
        jmp     L(ranks_ready)
