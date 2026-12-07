/* rcx still points at the first model bucket after WORD_MATCH. Its two full
 * keys have already been compared. A set metadata bit rules out a second
 * hit. The ordinary full-key comparison verifies every possible hit. */
#if   defined(TOKS_OVERFLOW_BY_BUCKET)
        cmp     byte ptr [rcx + 39], 255
        je      L(smiss)
#endif
