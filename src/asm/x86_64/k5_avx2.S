/* k5_avx2.S and its private AVX2 routines. */
#define TOKS_CANONICAL_WORD_FILL 1
#include "bpe/dictionary_regular.inc"
#include "bpe/dictionary_fresh_dispatch.inc"
#include "bpe/dictionary_fresh.inc"
#include "bpe/scan.inc"
#include "bpe/dictionary_mask_fresh.inc"
#include "bpe/dictionary_mask_warm.inc"
#include "bpe/dictionary_slot_warm_offsets.inc"
#include "bpe/dictionary_slot_fresh_offsets.inc"
#include "bpe/dictionary_slot_fresh_masks.inc"
#include "bpe/dictionary_slot_warm_masks.inc"
#include "bpe/dictionary_compact.inc"
#include "bpe/dictionary_interior.inc"
