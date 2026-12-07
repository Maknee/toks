/* haswell.h: the AVX2 fresh-text tokenization helpers (api.c, load.c, bpe_build.c).
 * Each includer defines the section it needs before including this file:
 *   TOKS_HSW_MASKS (api.c, load.c), TOKS_HSW_SCRATCH, TOKS_HSW_BATCH (api.c), TOKS_HSW_LOAD, TOKS_HSW_LOAD_RANKS (load.c),
 *   TOKS_HSW_BUILD (bpe_build.c). */

/* ---- boundary_masks.h ---- */
#if defined(TOKS_HSW_MASKS) && !defined(TOKS_HSW_SECTION_BOUNDARY_MASKS_H)
#define TOKS_HSW_SECTION_BOUNDARY_MASKS_H
/* Internal ABI between the cl100k scanner and the Xeon piece dictionaries. */
#ifndef TOKS_HSW_BOUNDARY_MASKS_H
#define TOKS_HSW_BOUNDARY_MASKS_H
#include "layout.h"
#include <stddef.h>

typedef struct {
    uint64_t bits;             /* bit j marks an end at byte base + j */
    uint32_t base;
    uint32_t reserved;
} toks_boundary_group;

typedef struct {
    toks_k3_args scan;
    toks_boundary_group *next;
} toks_boundary_scan;

_Static_assert(sizeof(toks_boundary_group) == 16 && offsetof(toks_boundary_group, base) == 8, "boundary group");
#define TOKS_HSW_BOUNDARY_BYTES ((sizeof(toks_boundary_group) * (TOKS_CHUNK_PIECES + 1u) + 63u) & ~UINT64_C(63))
_Static_assert(offsetof(toks_boundary_scan, next) == K3_SIZE, "boundary scanner arguments");
uint64_t toks_hsw_scan_boundary_masks(const toks_tables *, toks_boundary_scan *);
uint64_t toks_hsw_mask_dictionary(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_warm_masks(const toks_tables *, toks_k5_args *);
#endif
#endif

/* ---- warm_boundary.h ---- */
#if defined(TOKS_HSW_SCRATCH) && !defined(TOKS_HSW_SECTION_WARM_BOUNDARY_H)
#define TOKS_HSW_SECTION_WARM_BOUNDARY_H
#ifndef TOKS_HSW_WARM_BOUNDARY_H
#define TOKS_HSW_WARM_BOUNDARY_H
extern const volatile unsigned study_pool_mode;
uint64_t toks_hsw_warm_first(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_warm_pair(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_warm_wide(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_warm_indexed(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_warm_vector_key(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_warm_wide_vector_key(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_warm_first_crc(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_warm_folded_crc(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_warm_multiply(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_dual_control(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_dual_solo_short(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_dual_all(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_dual_short(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_key_mask(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_key_bits(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_key_blend(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_slot_group(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_slot_gather(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_slot_interleaved(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_slot_wide(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_slot_fused(const toks_tables *, toks_k5_args *);
uint64_t toks_home_direct_warm_masks(const toks_tables *, toks_k5_args *);
uint64_t toks_home_victim_warm_masks(const toks_tables *, toks_k5_args *);
uint64_t toks_home_rotated_warm_masks(const toks_tables *, toks_k5_args *);
#endif
#endif

/* ---- slot_dispatch.h ---- */
#if defined(TOKS_HSW_SCRATCH) && !defined(TOKS_HSW_SECTION_SLOT_DISPATCH_H)
#define TOKS_HSW_SECTION_SLOT_DISPATCH_H
/* Included only by the experimental BPE driver. An older scratch supplied
 * with ordinary magic retains its grouped keys until the next explicit init. */
#ifndef TOKS_HSW_SLOT_DISPATCH_H
#define TOKS_HSW_SLOT_DISPATCH_H

#define TOKS_SLOT_MAGIC (TOKS_SCRATCH_MAGIC ^ UINT64_C(0x0200000000000000))
extern const volatile unsigned toks_slot_mode;
uint64_t toks_hsw_slot_fresh_masks(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_slot_fresh_offsets(const toks_tables *, toks_k5_args *);
uint64_t toks_hsw_slot_warm_offsets(const toks_tables *, toks_k5_args *);

static int slot_eligible(const toks_ctx *ctx)
{
    return ctx->tier == TOKS_TIER_AVX2 && ctx->scr_extra == TOKS_HSW_BOUNDARY_BYTES &&
           ctx->t.tmpl == TOKS_TMPL_CL100K && !ctx->has_drop &&
           !(ctx->t.flags & TOKS_TF_TWIN) && !ctx->gen && !ctx->spm && !ctx->wp && !ctx->uni;
}

static uint64_t slot_init_magic(const toks_ctx *ctx)
{
#if defined(TOKS_ONE_SLOT_PACKAGE)
    return slot_eligible(ctx) ? TOKS_SLOT_MAGIC : TOKS_SCRATCH_MAGIC;
#else
    return slot_eligible(ctx) && toks_slot_mode >= 2u ? TOKS_SLOT_MAGIC : TOKS_SCRATCH_MAGIC;
#endif
}

/* Switching to a scalar context for the same model can reuse a bound
 * scratch. Exchange the middle two fields once, after validating the header. */
static void slot_restore_grouped(toks_scratch *h)
{
    uint8_t *cache=toks_scr_at(h,h->off_cache);
    size_t bytes=(size_t)toks_scr_short(h->cache_mib);
    for (size_t i=0; i<bytes; i+=TOKS_BUCKET) {
        uint8_t saved[16];
        memcpy(saved,cache+i+16,16);
        memcpy(cache+i+16,cache+i+32,16);
        memcpy(cache+i+32,saved,16);
    }
    h->magic=TOKS_SCRATCH_MAGIC;
}

#if defined(TOKS_ONE_SLOT_PACKAGE)
uint64_t toks_home_rotated_fresh_offsets(const toks_tables *, toks_k5_args *);
uint64_t toks_home_rotated_warm_offsets(const toks_tables *, toks_k5_args *);
uint64_t toks_home_rotated_fresh_masks(const toks_tables *, toks_k5_args *);
static uint64_t slot_interleaved_encode(const toks_tables *t, toks_k5_args *k, int masks, int warm)
{
    if (masks)
        return warm ? toks_home_rotated_warm_masks(t,k) : toks_home_rotated_fresh_masks(t,k);
    return warm ? toks_home_rotated_warm_offsets(t,k) : toks_home_rotated_fresh_offsets(t,k);
}
#else
static uint64_t slot_interleaved_encode(const toks_tables *t, toks_k5_args *k, int masks, int warm)
{
    if (!masks)
        return warm ? toks_hsw_slot_warm_offsets(t,k) : toks_hsw_slot_fresh_offsets(t,k);
    if (!warm) return toks_hsw_slot_fresh_masks(t,k);
    switch (toks_slot_mode) {
    case 3: return toks_hsw_slot_wide(t,k);
    case 4: return toks_hsw_slot_fused(t,k);
    default: return toks_hsw_slot_interleaved(t,k);
    }
}
#endif
#endif
#endif

/* ---- compact_scratch.h ---- */
#if defined(TOKS_HSW_SCRATCH) && !defined(TOKS_HSW_SECTION_COMPACT_SCRATCH_H)
#define TOKS_HSW_SECTION_COMPACT_SCRATCH_H
/* Private short-piece answers. Only a warm mask batch can use this tail.
 * A new epoch clears the active slots at the first such batch. */
#ifdef TOKS_COMPACT_FIXED_SLOTS
/* A scratch has storage for exactly this table. A build with a different
 * capacity cannot use this layout without the caller initializing it. */
#define TOKS_COMPACT_MAX TOKS_COMPACT_FIXED_SLOTS
#define TOKS_COMPACT_MAGIC (TOKS_SLOT_MAGIC ^ UINT64_C(0x1000000000000000) ^ ((uint64_t)TOKS_COMPACT_MAX << 32))
#define toks_compact_slots TOKS_COMPACT_FIXED_SLOTS
#else
#define TOKS_COMPACT_MAGIC (TOKS_SLOT_MAGIC ^ UINT64_C(0x0800000000000000))
#define TOKS_COMPACT_MAX 65536u
extern const volatile unsigned toks_compact_slots;
#endif
#define TOKS_COMPACT_HEADER 192u
#define TOKS_COMPACT_BYTES (63u + TOKS_COMPACT_HEADER + TOKS_COMPACT_MAX * 16u)
typedef struct { toks_k5_args call; void *workspace; } toks_compact_request;
_Static_assert(offsetof(toks_compact_request,workspace)==K5_SIZE,"compact workspace ABI");
uint64_t toks_compact_dictionary(const toks_tables *,toks_k5_args *,uint32_t);

static uint64_t compact_tail_bytes(const toks_ctx *ctx)
{
    return (ctx==NULL || slot_init_magic(ctx)==TOKS_SLOT_MAGIC) ? TOKS_COMPACT_BYTES : 0u;
}

static uint64_t compact_init_magic(const toks_ctx *ctx)
{
    return slot_init_magic(ctx)==TOKS_SLOT_MAGIC ? TOKS_COMPACT_MAGIC : slot_init_magic(ctx);
}

static void compact_initialize(uint8_t *tail)
{
    static const uint64_t high_masks[16]={0,0,0,0,0,0,0,0,0,0xff,0xffff,0xffffff,
        0xffffffff,UINT64_C(0xffffffffff),UINT64_C(0xffffffffffff),UINT64_C(0xffffffffffffff)};
    uint8_t *base=(void *)(uintptr_t)toks_align64((uintptr_t)tail);
    memcpy(base,high_masks,sizeof high_masks);
    memset(base+128,0,16);
}

static void *compact_prepare(uint8_t *tail, uint64_t epoch, unsigned slots)
{
    uint8_t *base=(void *)(uintptr_t)toks_align64((uintptr_t)tail);
    uint64_t previous, state=(epoch<<17) | slots;
    memcpy(&previous,base+128,sizeof previous);
    if (previous!=state) {
        uint32_t mask=(slots-1u)<<4;
        memset(base+TOKS_COMPACT_HEADER,0,(size_t)slots*16u);
        memcpy(base+128,&state,sizeof state);
        memcpy(base+136,&mask,sizeof mask);
    }
    return base;
}
#endif

/* ---- interior_batch.h ---- */
#if defined(TOKS_HSW_SCRATCH) && !defined(TOKS_HSW_SECTION_INTERIOR_BATCH_H)
#define TOKS_HSW_SECTION_INTERIOR_BATCH_H
/* Called with the last end produced by the scanner for this batch. Each
 * piece starts at or before that end. The interior kernel can read two
 * qwords from any such start when the segment has sixteen bytes left. */
uint64_t toks_interior_dictionary(const toks_tables *, toks_k5_args *, uint32_t);

static inline int toks_batch_has_room(uint64_t length, uint64_t last)
{
    return length >= 16u && last <= length - 16u;
}

static inline uint64_t toks_encode_bounded_batch(const toks_tables *tables,
                                                 toks_k5_args *call,
                                                 uint32_t mask, uint64_t last)
{
    if (toks_batch_has_room(call->len, last)) {
        return toks_interior_dictionary(tables, call, mask);
    }
    return toks_compact_dictionary(tables, call, mask);
}
#endif

/* ---- boundary_batch.inc ---- */
#if defined(TOKS_HSW_BATCH) && !defined(TOKS_HSW_SECTION_BOUNDARY_BATCH_INC)
#define TOKS_HSW_SECTION_BOUNDARY_BATCH_INC
/* Included by the Xeon research build of api.c, after k5_run_with_last. */
extern const volatile unsigned study_boundary_mode;
#define BOUNDARY_COUNT(i, value) ((void)0)

static void add_scalar_ends(toks_boundary_scan *b, toks_boundary_group *groups, uint64_t n)
{
    for (uint64_t i = 0; i < n; ++i) {
        uint32_t end = b->scan.ends[i];
        if (b->next != groups && end - b->next[-1].base < 64u) {
            b->next[-1].bits |= UINT64_C(1) << (end - b->next[-1].base);
        } else {
            b->next->base = end;
            b->next->bits = 1u;
            ++b->next;
        }
    }
}

static uint64_t boundary_scan_batch(const toks_tables *t, const uint8_t *seg, uint64_t len, uint64_t pos,
                                    uint32_t *ends, toks_boundary_group *groups, uint64_t *last)
{
    toks_boundary_scan b = {{.text = seg, .pos = pos, .len = len}, groups};
    uint64_t n = 0u;
    while (b.scan.pos < len && n < TOKS_CHUNK_PIECES) {
        uint64_t m;
        b.scan.ends = ends + n;
        b.scan.cap = TOKS_CHUNK_PIECES - n;
        if (b.scan.pos < b.scan.rsv) {
            b.scan.cap = 1u;              /* the ordinary scalar continuation advances one piece */
            m = toks_k3_scan_cl100k_c(t, &b.scan);
        } else if (!toks_k3_short(toks_k3_scan_cl100k_c, t, &b.scan, &m)) {
            m = toks_hsw_scan_boundary_masks(t, &b);
            n += m;
            BOUNDARY_COUNT(4, m);
            BOUNDARY_COUNT(6, 1u);
            if (!b.scan.rsv) { break; }
            continue;
        }
        add_scalar_ends(&b, groups, m);
        n += m;
        BOUNDARY_COUNT(5, m);
        BOUNDARY_COUNT(7, 1u);
    }
    b.next->bits = 0;
    *last = b.scan.pos;
    BOUNDARY_COUNT(0, 1u);
    BOUNDARY_COUNT(1, b.scan.pos - pos);
    BOUNDARY_COUNT(2, n);
    BOUNDARY_COUNT(3, (uint64_t)(b.next - groups));
    return n;
}

static __attribute__((noinline)) uint64_t boundary_round(const toks_ctx *ctx, toks_scratch *h, const uint8_t *seg,
                                                         uint64_t len, uint64_t pos, uint32_t *ends, emit *e,
                                                         unsigned mode)
{
#ifdef TOKS_HSW_BOUNDARY_SCRATCH
    toks_boundary_group *groups = (toks_boundary_group *)(void *)toks_scr_at(h, h->off_bounce - TOKS_HSW_BOUNDARY_BYTES);
#else
    toks_boundary_group groups[TOKS_CHUNK_PIECES + 1u];
#endif
    uint64_t end;
    uint64_t n = boundary_scan_batch(&ctx->t, seg, len, pos, ends, groups, &end);
    if (mode == 1u) {
        uint32_t *dst = ends;
        for (const toks_boundary_group *g = groups; g->bits; ++g) {
            for (uint64_t bits = g->bits; bits; bits &= bits - 1u) {
                *dst++ = g->base + (uint32_t)__builtin_ctzll(bits);
            }
        }
        k5_run(ctx, h, seg, len, ends, n, pos, e);
    } else {
        k5_run_with_last(ctx, h, seg, len, (const uint32_t *)(const void *)groups, n, pos, end, 1, e);
    }
    return end;
}
#undef BOUNDARY_COUNT
#endif

/* ---- character_cuts.inc ---- */
#if defined(TOKS_HSW_LOAD) && !defined(TOKS_HSW_SECTION_CHARACTER_CUTS_INC)
#define TOKS_HSW_SECTION_CHARACTER_CUTS_INC
/* A boundary is safe if no model token can contain the surrounding bytes.
 * Index each three-byte pattern by its three payload fields in memory order.
 * risk has one bit per last byte of the next character. Collisions keep the
 * ordinary merge path. The table also stores merge-only BPE of each triple. */
#include "bpe.h"
#if defined(STUDY_CHARACTER_PAIRS) || defined(TOKS_OPT_XEON)
#include "kernels.h"
#endif
#include <immintrin.h>
#ifndef TOKS_OPT_XEON
#include <stdlib.h>
#endif
#include <string.h>

typedef struct {
    uint64_t risk;
    uint32_t first, second;
} cut_row;
_Static_assert(sizeof(cut_row) == 16, "four rows per cache line");
#define CUT_ROW_COUNT 65536u
#define CUT_TABLE_BYTES (CUT_ROW_COUNT * sizeof(cut_row))
#define CUT_READ(p, field, value) (value)

/* Both orders describe the same 65,536 triples. Keep wildcard expansion in
 * byte-payload order, then choose the physical row for that triple. */
static inline uint32_t cut_slot(uint32_t i) { return i; }
#define CUT_KEY(v) _pext_u32((v), 0x3f3f0fu)

#ifdef TOKS_OPT_XEON
#define CUT_MODE 2u
#else
extern const volatile unsigned study_cut_mode;
#define CUT_MODE study_cut_mode
#define toks_hsw_cut_encode study_cut_encode
#define toks_hsw_merge_bytes_avx2 study_merge_bytes_avx2
int64_t __real_toks_load(toks_ctx **, const char *, const toks_load_opts *);
void __real_toks_unload(toks_ctx *);
#endif
uint64_t toks_hsw_merge_bytes_avx2(const toks_tables *, toks_k6_args *);

static void crossing(cut_row *rows, const uint8_t *p, size_t left, size_t right)
{
    if ((p[-1] & 0xc0) != 0x80 || (p[0] & 0xf0) != 0xe0) return;
    unsigned first = (p[-1] & 63u) << 10, count = 1024;
    if (left >= 2) {
        if ((p[-2] & 0xc0) != 0x80) return;
        first |= (p[-2] & 63u) << 4;
        count = 16;
    }
    if (left >= 3) {
        if ((p[-3] & 0xf0) != 0xe0) return;
        first |= p[-3] & 15u;
        count = 1;
    }
    if (right >= 2 && (p[1] & 0xc0) != 0x80) return;
    uint64_t bits = UINT64_MAX;
    if (right >= 3) {
        if ((p[2] & 0xc0) != 0x80) return;
        bits = UINT64_C(1) << (p[2] & 63u);
    }
    for (unsigned i = first; i < first + count; ++i) rows[cut_slot(i)].risk |= bits;
}

static int supports_cut_rows(const toks_ctx *ctx)
{
    const toks_tables *t = &ctx->t;
    if (t->algo != TOKS_ALGO_BPE_BYTELEVEL || !t->byte2id || !t->bytepair || !t->merge_slots) return 0;
    for (unsigned b = 0; b < 256; ++b) {
        if (t->byte2id[b] == UINT32_MAX) return 0;
    }
    return 1;
}

static void fill_cut_rows(toks_tables *t, cut_row *rows)
{
    memset(rows, 0, CUT_TABLE_BYTES);
    for (uint32_t id = 0; id < t->n_ids; ++id) {
        const uint8_t *bytes = t->tok_bytes + t->tok_off[id];
        size_t n = t->tok_off[id+1] - t->tok_off[id];
        for (size_t j = 1; j < n; ++j) crossing(rows,bytes+j,j,n-j);
    }
    bpe_mt mt = bpe_mt_of(t);
    for (uint32_t index = 0; index < CUT_ROW_COUNT; ++index) {
        unsigned a = 0xe0 | (index & 15), b = 0x80 | ((index >> 4) & 63), c = 0x80 | (index >> 10);
        uint32_t first = t->byte2id[a], second = t->byte2id[b], last = t->byte2id[c];
        uint32_t ab = t->bytepair[(a << 8) | b], bc = t->bytepair[(b << 8) | c];
        unsigned n = 3;
        if (ab != TOKS_PRIO_NONE || bc != TOKS_PRIO_NONE) {
            if (ab <= bc) {
                first = mt.r2i ? mt.r2i[ab] : ab;
                second = last;
            } else {
                second = mt.r2i ? mt.r2i[bc] : bc;
            }
            n = 2;
            uint32_t rank = bpe_mt_find(&mt,bpe_pair_key(first,second));
            if (rank != TOKS_PRIO_NONE) {
                first = mt.r2i ? mt.r2i[rank] : rank;
                n = 1;
            }
        }
        cut_row *row = rows + cut_slot(index);
        row->first = first | (n << TOKS_VAL_COUNT_SHIFT);
        row->second = second;
    }
    t->rsv[0] = (uintptr_t)rows;
}

#ifdef TOKS_OPT_XEON
/* The directory loader, in-memory loader and tiktoken loader share build_cfg.
 * Build once per applicable model. The regular merge path also works when
 * the optional allocation fails. The table is read-only during encoding. */
static void toks_hsw_cut_init(toks_ctx *ctx)
{
    if (TOKS_RUN(K5, ctx->tier) != TOKS_TIER_AVX2 || !supports_cut_rows(ctx)) return;
    uint8_t *block = toks_plat_arena(CUT_TABLE_BYTES);
    if (!block) return;
    cut_row *rows = toks_tab(block, 0u, CUT_TABLE_BYTES, TOKS_X(0u, 8u));
    fill_cut_rows(&ctx->t, rows);
    toks_tab_seal(block, CUT_TABLE_BYTES);
}

static void toks_hsw_cut_free(toks_ctx *ctx)
{
    const void *rows = (const void *)(uintptr_t)ctx->t.rsv[0];
    if (rows) toks_tab_free(toks_tab_owner(rows), CUT_TABLE_BYTES);
}
#else
int64_t __wrap_toks_load(toks_ctx **out, const char *path, const toks_load_opts *opts)
{
    int64_t rc = __real_toks_load(out, path, opts);
    if (rc || !supports_cut_rows(*out)) return rc;
    cut_row *rows = aligned_alloc(64, CUT_TABLE_BYTES);
    if (!rows) {
        __real_toks_unload(*out);
        *out = NULL;
        return TOKS_E_NOMEM;
    }
    fill_cut_rows(&(*out)->t, rows);
    return 0;
}

void __wrap_toks_unload(toks_ctx *ctx)
{
    if (ctx) free((void *)(uintptr_t)ctx->t.rsv[0]);
    __real_toks_unload(ctx);
}
#endif

/* The caller checks for three available bytes. A final triple can end exactly
 * at a guard page. BMI2 packs the three payload fields into the row number. */
static inline uint32_t triple(const uint8_t *p)
{
    uint16_t pair;
    memcpy(&pair,p,sizeof pair);
    return pair | ((uint32_t)p[2] << 16);
}

static inline unsigned emit_triple(const toks_tables *t, const cut_row *row, const uint8_t *p, uint32_t *out)
{
    uint32_t first = CUT_READ(p, 1u, row->first);
    unsigned n = first >> TOKS_VAL_COUNT_SHIFT;
    out[0] = first & TOKS_ID_MASK;
    if (n >= 2) out[1] = row->second;
    if (n == 3) out[2] = t->byte2id[p[2]];
    return n;
}

/* The whole-piece vocabulary probe, when required, has already run. Each
 * subproblem must use merge-only BPE, including when its bytes name a token
 * for which the model has an ignore_merges shortcut. */
__attribute__((target("avx2,bmi2")))
uint64_t toks_hsw_cut_encode(const toks_tables *t, toks_k6_args *a)
{
    const uint8_t *p = a->piece;
    uint64_t len = a->len;
    const cut_row *rows = (const void *)(uintptr_t)t->rsv[0];
    if (!rows || len % 3) return 0;
    const unsigned mode = CUT_MODE;
    for (uint64_t i = 0; i < len; i += 3) {
        uint32_t v = triple(p+i);
        if ((v & 0xc0c0f0u) != 0x8080e0u) return 0;
        if (mode == 1 && i+3 < len &&
            ((rows[CUT_KEY(v)].risk >> (p[i+5]&63)) & 1)) return 0;
    }
    uint64_t start = 0, written = 0;
    for (uint64_t i = 0; i < len; i += 3) {
        const cut_row *row = rows + CUT_KEY(triple(p+i));
        if (mode != 1 && i+3 < len && ((CUT_READ(p+i, 0u, row->risk) >> (p[i+5]&63)) & 1)) {
            continue;
        }
        if (start == i) {
            written += emit_triple(t,row,p+i,a->out+written);
        } else {
            if (start == 0 && i+3 == len) return 0;
            toks_k6_args group = {.piece=p+start, .len=i+3-start, .out=a->out+written,
                                  .work=a->work, .work_bytes=a->work_bytes};
            written += toks_hsw_merge_bytes_avx2(t,&group);
        }
        start = i+3;
    }
    a->n_out = written;
    a->merges = len-written;
    return written;
}
#endif

/* ---- ordered_ranks.h ---- */
#if defined(TOKS_HSW_LOAD_RANKS) && !defined(TOKS_HSW_SECTION_ORDERED_RANKS_H)
#define TOKS_HSW_SECTION_ORDERED_RANKS_H
/* A rule's position among rules for the same token preserves distinctions
 * such as (aaa,a) and (a,aaa). All canonical priorities remain available to
 * the C encoder. Only the selected assembly kernel reads these new values. */
#ifndef TOKS_HSW_ORDERED_RANKS_H
#define TOKS_HSW_ORDERED_RANKS_H

#if TOKS_ORDER_POSITION_BITS != 7 && TOKS_ORDER_POSITION_BITS != 8
#error "a short piece needs seven or eight position bits"
#endif
#define TOKS_ORDER_SPLIT_BITS 7u
#define TOKS_ORDER_VALUE_BITS (32u - TOKS_ORDER_POSITION_BITS)
#define TOKS_ORDER_VALUE_MASK ((UINT32_C(1) << TOKS_ORDER_VALUE_BITS) - 1u)

static int rank_order_fits(const toks_tables *t)
{
    if (!t->rank2id || !t->bytepair || !t->n_merges ||
        t->merge_maxprobe > (UINT64_C(1) << TOKS_ORDER_POSITION_BITS)) { return 0; }
    uint32_t previous = 0u, split = 0u;
    for (uint32_t rank = 0u; rank < t->n_merges; ++rank) {
        uint32_t id = t->rank2id[rank];
        if (id < previous || id > (TOKS_ORDER_VALUE_MASK >> TOKS_ORDER_SPLIT_BITS)) { return 0; }
        split = rank && id == previous ? split + 1u : 0u;
        if (split >= (1u << TOKS_ORDER_SPLIT_BITS) ||
            ((id << TOKS_ORDER_SPLIT_BITS) | split) >= TOKS_ORDER_VALUE_MASK) { return 0; }
        previous = id;
    }
    return 1;
}

static uint32_t rank_order_value(const toks_tables *t, uint32_t rank)
{
    if (rank == TOKS_PRIO_NONE) { return rank; }
    uint32_t id = t->rank2id[rank], first = rank;
    while (first && t->rank2id[first - 1u] == id) { --first; }
    return (id << TOKS_ORDER_SPLIT_BITS) | (rank - first);
}
#endif
#endif

/* ---- rank_tags.h ---- */
#if defined(TOKS_HSW_LOAD_RANKS) && !defined(TOKS_HSW_SECTION_RANK_TAGS_H)
#define TOKS_HSW_SECTION_RANK_TAGS_H
/* A model may use eight exact low-word comparisons if two different 42-bit
 * keys with the same low word have disjoint search intervals. */
#ifndef TOKS_HSW_RANK_TAGS_H
#define TOKS_HSW_RANK_TAGS_H
#include "bpe.h"
#ifdef TOKS_ORDER_POSITION_BITS
#endif

typedef struct {
    uint32_t tag[8];
    uint32_t rank[8];
} toks_rank_tag_line;
_Static_assert(sizeof(toks_rank_tag_line) == 64, "one cache line per bucket");

enum { TOKS_RANK_TAG_SHADOW, TOKS_RANK_TAG_PLAIN, TOKS_RANK_TAG_BOUND };
#ifdef TOKS_FIXED_RANK_BOUND
#define toks_rank_tag_mode TOKS_RANK_TAG_BOUND
#else
extern const unsigned toks_rank_tag_mode;
#endif

static uint64_t rank_tag_min_gap(unsigned shift)
{
    if (!shift || shift >= 64) { return 0; }
    uint64_t nearest = UINT64_MAX;
    for (uint64_t d = 1; d < 1024; ++d) {
        uint64_t delta = (d << 32) * TOKS_FIB64;
        uint64_t back = 0u - delta;
        uint64_t distance = delta < back ? delta : back;
        if (distance < nearest) { nearest = distance; }
    }
    /* Rounding down both endpoints can move them at most one bucket closer.
     * Their minimum separation is floor(distance / bucket_width). */
    return nearest >> shift;
}


static void rank_tags_init(toks_ctx *ctx)
{
    toks_tables *t = &ctx->t;
    if (!t->merge_slots || !t->n_merges || ctx->spm || ctx->uni || ctx->wp ||
        (ctx->tier != TOKS_TIER_AVX2 && ctx->tier != TOKS_TIER_AVX512)) { return; }
    uint64_t count = t->merge_mask + 1u, probes = t->merge_maxprobe;
    if (!probes || probes > count || probes > rank_tag_min_gap((unsigned)t->merge_shift) ||
        probes > 512u) { return; }
    /* Keeping the first probes-1 lines again lets a wrapped search walk
     * forward. The bound guarantees that the copy covers the longest walk. */
    uint64_t bytes = (count + probes - 1u) * sizeof(toks_rank_tag_line);
    unsigned bound_shift = 23u;
#ifdef TOKS_ORDER_POSITION_BITS
    int ordered = toks_rank_tag_mode == TOKS_RANK_TAG_BOUND && rank_order_fits(t);
    if (ordered) {
        bytes += 65536u * sizeof(uint32_t);
        bound_shift = TOKS_ORDER_VALUE_BITS;
    }
#endif
    uint8_t *arena = toks_plat_arena(bytes);
    if (!arena) { return; }
    toks_rank_tag_line *lines = (void *)toks_tab(arena, 0u, bytes, TOKS_X(0u, 8u));
    int bounded = toks_rank_tag_mode == TOKS_RANK_TAG_BOUND;
    memset(lines, 0xff, (size_t)(count * sizeof *lines));
    for (uint64_t b = 0; b < count; ++b) {
        for (unsigned lane = 0; lane < 8; ++lane) {
            uint64_t slot = t->merge_slots[8u * b + lane];
            lines[b].rank[lane] = bounded ? 0u : UINT32_MAX;
            if (slot == BPE_EMPTY_SLOT) { continue; }
            uint64_t key = slot >> TOKS_PRIO_BITS;
            uint32_t rank = (uint32_t)(slot & BPE_PRIO_MASK);
#if defined(TOKS_ORDER_POSITION_BITS) && !defined(TOKS_ORDER_SHADOW)
            if (ordered) { rank = rank_order_value(t, rank); }
#endif
            lines[b].tag[lane] = (uint32_t)key;
            lines[b].rank[lane] = bounded ? rank + 1u : rank;
        }
    }
    if (bounded) {
        /* The high bits belong to the home bucket, including when its furthest
         * member wraps to an earlier address in the allocation. */
        for (uint64_t b = 0; b < count; ++b) {
            for (unsigned lane = 0; lane < 8; ++lane) {
                uint64_t slot = t->merge_slots[8u * b + lane];
                if (slot == BPE_EMPTY_SLOT) { continue; }
                uint64_t key = slot >> TOKS_PRIO_BITS;
                uint64_t home = (key * TOKS_FIB64) >> t->merge_shift;
                uint32_t distance = (uint32_t)((b - home) & t->merge_mask);
                uint32_t *last = &lines[home].rank[7];
                if (distance > (*last >> bound_shift)) {
                    *last = (*last & ((1u << bound_shift) - 1u)) | (distance << bound_shift);
                }
            }
        }
    }
    memcpy(lines + count, lines, (size_t)((probes - 1u) * sizeof *lines));
#ifdef TOKS_ORDER_POSITION_BITS
    uint32_t *bp = NULL;
    if (ordered) {
        bp = (void *)(lines + count + probes - 1u);
        for (unsigned i = 0; i < 65536u; ++i) {
            bp[i] = rank_order_value(t, t->bytepair[i]);
        }
    }
#endif
    toks_tab_seal(arena, bytes);
    t->rsv[4] = toks_rank_tag_mode == TOKS_RANK_TAG_PLAIN ? (uintptr_t)lines : 0u;
#ifdef TOKS_ORDER_POSITION_BITS
    if (bp) { t->rsv[4] = (uintptr_t)bp; }
#endif
    t->rsv[5] = bounded ? (uintptr_t)lines : 0u;
    t->rsv[6] = (uintptr_t)lines;
    t->rsv[7] = bytes;
}

static void rank_tags_free(toks_ctx *ctx)
{
    const void *p = (const void *)(uintptr_t)ctx->t.rsv[6];
    if (p) { toks_tab_free(toks_tab_owner(p), ctx->t.rsv[7]); }
}
#endif
#endif

/* ---- word_overflow.h ---- */
#if defined(TOKS_HSW_BUILD) && !defined(TOKS_HSW_SECTION_WORD_OVERFLOW_H)
#define TOKS_HSW_SECTION_WORD_OVERFLOW_H
/* After all model words are seated, record which hashes can have an entry in
 * their second bucket. Byte 39 is bits 24..31 of the first value's second
 * ID lane. Output IDs use only bits 0..20 of that lane. In older images the
 * byte is zero, which permits every second lookup. */
static void mark_word_overflow(uint8_t *words, uint64_t buckets)
{
    uint64_t mask = buckets - 1u;
    for (uint64_t b = 0; b < buckets; ++b) {
        words[b * TOKS_BUCKET + 39] = 0xffu;
    }
    for (uint64_t b = 0; b < buckets; ++b) {
        const uint8_t *line = words + b * TOKS_BUCKET;
        for (unsigned way = 0; way < 2; ++way) {
            const uint8_t *entry = line + 16u * way;
            if (entry[15] == 0u) { continue; }
            bpe_key key;
            memcpy(&key, entry, sizeof key);
            uint32_t hash = bpe_key_hash(key);
            uint64_t first = hash & mask;
            if (first != b) {
                words[first * TOKS_BUCKET + 39] &= (uint8_t)~(1u << (hash >> 29));
            }
        }
    }
}
#endif
