#ifndef ENC_QUAD_H
#define ENC_QUAD_H

#include <stdint.h>

/*
 * Quadrature decoding of one encoder, all four edges of a cycle (x4), as
 * plain C so the host can test it (test/ui/enc_quad_test.c). src/enc_x4.c
 * feeds it from the scan.
 *
 * The stock decoding counts contact A's two edges only, 36 steps a turn.
 * Here every edge is a fine step, 72 a turn, and two of them make a normal
 * step, so the normal count per turn stays the same.
 */

/* Both contacts changed between two scans: one edge was missed. If the
 * encoder moved at most this many scans ago (2 ms each), it's taken as two
 * edges in the same direction, otherwise the direction is unknown and it
 * doesn't count. */
#define ENC_QUAD_RECENT_SCANS 10

typedef struct {
    uint8_t prev;   /* the last scan: contact A in bit 0, B in bit 1 */
    uint8_t primed; /* prev is valid */
    int8_t dir;     /* the last direction, 0 = none lately */
    uint8_t idle;   /* scans since the last edge, up to the limit above */
} enc_quad_t;

/* One scan. Returns the fine steps since the last one: 0, +-1, or +-2
 * after a missed edge; positive is clockwise. */
static inline int enc_quad_step(enc_quad_t *q, uint8_t ab)
{
    /* [previous][now]; clockwise is B, AB, A, none. 2 = missed an edge. */
    static const int8_t table[4][4] = {
        { 0, -1,  1,  2},
        { 1,  0,  2, -1},
        {-1,  2,  0,  1},
        { 2,  1, -1,  0},
    };
    ab &= 3;
    if (!q->primed) {
        q->primed = 1;
        q->prev = ab;
        return 0;
    }
    int step = table[q->prev][ab];
    q->prev = ab;
    if (step == 0) {
        if (q->idle < ENC_QUAD_RECENT_SCANS) {
            q->idle++;
        } else {
            q->dir = 0;
        }
        return 0;
    }
    q->idle = 0;
    if (step == 2) {
        return 2 * q->dir;
    }
    q->dir = (int8_t)step;
    return step;
}

/* Takes the whole normal steps (two fine ones each) out of *fine and leaves
 * the odd one there for the next call. */
static inline int enc_quad_take_steps(int *fine)
{
    int steps = *fine / 2;
    *fine -= steps * 2;
    return steps;
}

#endif
