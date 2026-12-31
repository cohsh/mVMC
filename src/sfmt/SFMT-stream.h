/**
 * @file SFMT-stream.h
 * @brief Independent, copyable SFMT-19937 streams for scalar C and CUDA.
 *
 * @author Mutsuo Saito (Hiroshima University)
 * @author Makoto Matsumoto (Hiroshima University)
 *
 * Copyright (C) 2006, 2007 Mutsuo Saito, Makoto Matsumoto and Hiroshima
 * University. All rights reserved.
 *
 * The new BSD License is applied to this software, see LICENSE.txt
 */
#ifndef MVMC_SFMT_STREAM_H
#define MVMC_SFMT_STREAM_H

#include <stdint.h>

#ifdef __CUDACC__
#define SFMT_STREAM_HD __host__ __device__
#else
#define SFMT_STREAM_HD
#endif

/* The private SIMD parameter header also uses these constants. Do not
 * expose its short macro names to callers of the stream interface. */
enum {
    SFMT_BLOCKS = 19937 / 128 + 1, SFMT_WORDS = 4 * SFMT_BLOCKS,
    SFMT_POS1 = 122, SFMT_SL1 = 18, SFMT_SL2 = 1, SFMT_SR1 = 11, SFMT_SR2 = 1
};
#define SFMT_MSK1 0xdfffffefU
#define SFMT_MSK2 0xddfecb7fU
#define SFMT_MSK3 0xbffaffffU
#define SFMT_MSK4 0xbffffff6U

typedef struct {
    uint32_t u[4];
} SFMTBlock;

typedef struct {
    SFMTBlock blocks[SFMT_BLOCKS];
    int idx;
} SFMTStream;

/* Copy the current initialized CPU generator without drawing a word. */
#ifdef __cplusplus
extern "C"
#endif
void sfmtExport(SFMTStream *out);

/* One step of the recursion joins four blocks. The first two lie far
 * behind the new one. Preserve each word for the byte carry into the next
 * lane. The two 128-bit shifts in SFMT-19937 are one byte. */
static SFMT_STREAM_HD inline SFMTBlock sfmtSource(const SFMTBlock *a, const SFMTBlock *b) {
    const uint32_t mask[4] = {SFMT_MSK1, SFMT_MSK2, SFMT_MSK3, SFMT_MSK4};
    SFMTBlock out;
    uint32_t carry = 0;
    for (int i = 0; i < 4; ++i) {
        const uint32_t word = a->u[i];
        const uint32_t left = (word << (8 * SFMT_SL2)) | carry;
        carry = word >> (32 - 8 * SFMT_SL2);
        out.u[i] = word ^ left ^ ((b->u[i] >> SFMT_SR1) & mask[i]);
    }
    return out;
}

/* The other two are the last blocks before the new one. */
static SFMT_STREAM_HD inline SFMTBlock sfmtLink(const SFMTBlock *source, const SFMTBlock *c,
                                                const SFMTBlock *d) {
    SFMTBlock out;
    for (int i = 0; i < 4; ++i) {
        uint32_t right = c->u[i] >> (8 * SFMT_SR2);
        if (i < 3) right |= c->u[i + 1] << (32 - 8 * SFMT_SR2);
        out.u[i] = source->u[i] ^ right ^ (d->u[i] << SFMT_SL1);
    }
    return out;
}

/* The output can alias any input. */
static SFMT_STREAM_HD inline void sfmtRecursion(SFMTBlock *out, const SFMTBlock *a,
                                               const SFMTBlock *b, const SFMTBlock *c,
                                               const SFMTBlock *d) {
    const SFMTBlock source = sfmtSource(a, b);
    *out = sfmtLink(&source, c, d);
}

/* A refill replaces each block by its source and links the sources in
 * order. The sources of one span need no result of the same span, so
 * several lanes can form them together before one of them links the span. */
enum { SFMT_SPAN = SFMT_BLOCKS - SFMT_POS1 };

static SFMT_STREAM_HD inline void sfmtSources(SFMTBlock *blocks, int first, int lane, int width) {
    const int end = first + SFMT_SPAN < SFMT_BLOCKS ? first + SFMT_SPAN : SFMT_BLOCKS;
    for (int i = first + lane; i < end; i += width)
        blocks[i] = sfmtSource(blocks + i, blocks + (i + SFMT_POS1) % SFMT_BLOCKS);
}

static SFMT_STREAM_HD inline void sfmtLinks(SFMTBlock *blocks, int first) {
    const int end = first + SFMT_SPAN < SFMT_BLOCKS ? first + SFMT_SPAN : SFMT_BLOCKS;
    SFMTBlock older = blocks[(first + SFMT_BLOCKS - 2) % SFMT_BLOCKS];
    SFMTBlock newer = blocks[(first + SFMT_BLOCKS - 1) % SFMT_BLOCKS];
#ifdef __CUDACC__
#pragma unroll 4
#endif
    for (int i = first; i < end; ++i) {
        const SFMTBlock next = sfmtLink(blocks + i, &older, &newer);
        blocks[i] = next;
        older = newer;
        newer = next;
    }
}

static SFMT_STREAM_HD inline void sfmtRefill(SFMTBlock *blocks) {
    for (int first = 0; first < SFMT_BLOCKS; first += SFMT_SPAN) {
        sfmtSources(blocks, first, 0, 1);
        sfmtLinks(blocks, first);
    }
}

/* A caller that keeps the preceding block can read at negative positions. */
static SFMT_STREAM_HD inline uint32_t sfmtWord(const SFMTBlock *blocks, int i) {
    return blocks[i >> 2].u[i & 3];
}

static SFMT_STREAM_HD inline uint32_t sfmtTake(SFMTBlock *blocks, int *position) {
    if (*position >= SFMT_WORDS) {
        sfmtRefill(blocks);
        *position = 0;
    }
    return sfmtWord(blocks, (*position)++);
}

/* Each stream has one owner. The cursor may be in the middle of a block. */
static SFMT_STREAM_HD inline uint32_t sfmtNext(SFMTStream *state) {
    return sfmtTake(state->blocks, &state->idx);
}

/* Isaku Wada's conversion to the half-open interval [0,1). */
static SFMT_STREAM_HD inline double sfmtReal(uint32_t word) {
    return word * (1.0 / 4294967296.0);
}

#undef SFMT_STREAM_HD
#endif
