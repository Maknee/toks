/* The caller has proved that all piece starts have sixteen readable bytes.
 * These builds use the public out-of-line compact lookup. */
        cmp     rcx, 1
        je      L(one)
#if TOKS_INTERIOR_MODE == 4
        cmp     rcx, 7
        jbe     L(compact_probe)
        cmp     rcx, 15
        ja      L(k6)
#else
        cmp     rcx, 15
        ja      L(k6)
#if TOKS_INTERIOR_MODE == 2
        /* One 10-byte NOP preserves the address of every following instruction. */
        .byte   0x66,0x2e,0x0f,0x1f,0x84,0x00,0x00,0x00,0x00,0x00
#elif TOKS_INTERIOR_MODE != 3
#error "Select the padded, compact, or short-first interior loop"
#endif
        cmp     ecx, 7
        jbe     L(compact_probe)
#endif
