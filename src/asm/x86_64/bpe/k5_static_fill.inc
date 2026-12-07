/* xmm2 holds the four masked IDs. Word 3 of xmm3 contains the high part
 * of ID 1 plus the model-only overflow byte. Restore the canonical packed
 * value before any static hit enters a writable cache. Keep the count in
 * ID 0 and the generation in IDs 2 and 3. */
#ifdef TOKS_CANONICAL_WORD_FILL
        vpblendw xmm3, xmm3, xmm2, 8
#endif
        vpor    xmm3, xmm3, xmmword ptr [rsp + S_TWV]
