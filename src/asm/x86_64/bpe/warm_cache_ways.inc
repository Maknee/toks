        vpxor   xmm2, xmm0, xmmword ptr [rax]
        vptest  xmm2, xmm2
        jnz     L(cache_way_one)
        vmovdqu xmm3, xmmword ptr [rax+32]
        jmp     L(cache_tag)
L(cache_way_one):
        vpxor   xmm2, xmm0, xmmword ptr [rax+16]
        vptest  xmm2, xmm2
        jnz     L(cmiss)
        vmovdqu xmm3, xmmword ptr [rax+48]
L(cache_tag):
