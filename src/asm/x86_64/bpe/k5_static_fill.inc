#ifdef TOKS_CANONICAL_WORD_FILL
        vpblendw xmm3, xmm3, xmm2, 8
#endif
        vpor    xmm3, xmm3, xmmword ptr [rsp + S_TWV]
