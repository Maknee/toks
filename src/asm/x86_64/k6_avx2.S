/* k6_avx2.S and its private AVX2 routines: the base, rank-tag and ordered-rank merge loops from one source. */
#define TOKS_CANONICAL_WORD_FILL 1
#include "bpe/merge.inc"
#define TOKS_K6_TAGBOUND 1
#include "bpe/merge.inc"
#undef TOKS_K6_TAGBOUND
#define TOKS_K6_ORDERED 1
#include "bpe/merge.inc"
#undef TOKS_K6_ORDERED
