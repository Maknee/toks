        lea     edi, [rcx*8]
        bzhi    rax, qword ptr [rsi], rdi
#if   defined(TOKS_KEY_MASK)
        mov     rdx, qword ptr [rsi + 8]
        and     rdx, qword ptr [r11 + rcx*8 - 128]
#else
#error "Select a uniform key constructor"
#endif
        shl     rcx, 56
        or      rdx, rcx
        vmovq   xmm0, rax
        vpinsrq xmm0, xmm0, rdx, 1
