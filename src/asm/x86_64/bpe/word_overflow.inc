#if   defined(TOKS_OVERFLOW_BY_BUCKET)
        cmp     byte ptr [rcx + 39], 255
        je      L(smiss)
#endif
