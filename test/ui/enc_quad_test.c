/* The encoders' x4 decoding (src/enc_quad.h). */
#include <stdio.h>
#include "enc_quad.h"

static int g_fail;
#define CHECK_EQ(got, want, what)                                              \
    do {                                                                       \
        int g_ = (got), w_ = (want);                                           \
        if (g_ != w_) {                                                        \
            g_fail++;                                                          \
            fprintf(stderr, "FAIL %s:%d: %s: %d, want %d\n", __FILE__, __LINE__, what, g_, w_); \
        }                                                                      \
    } while (0)

/* The contacts in clockwise order (A in bit 0, B in bit 1). */
static const uint8_t CW[4] = {2, 3, 1, 0};

/* The stock decoding, from the SDK's enc.c, to compare with. */
typedef struct {
    uint8_t a, b, up, down;
} stock_t;

static int stock_step(stock_t *s, uint8_t ab)
{
    s->a = (uint8_t)(s->a << 1 | (ab & 1));
    s->b = (uint8_t)(s->b << 1 | (ab >> 1 & 1));
    uint8_t a = s->a & 3, b = s->b & 3;
    if (s->down) {
        if (b == 2 && a == 0) { s->down = 0; return -1; }
    } else if (b == 1 && a == 3) { s->down = 1; return -1; }
    if (s->up) {
        if (a == 2 && b == 0) { s->up = 0; return 1; }
    } else if (a == 1 && b == 3) { s->up = 1; return 1; }
    return 0;
}

/* Turns n edges (negative = back) from *pos, `scans` scans each. */
static int turn(enc_quad_t *q, stock_t *s, int *pos, int n, int scans, int *stock)
{
    int sum = 0, d = n < 0 ? -1 : 1;
    for (int i = 0; i != n; i += d) {
        *pos += d;
        for (int k = 0; k < scans; k++) {
            uint8_t ab = CW[*pos & 3];
            sum += enc_quad_step(q, ab);
            *stock += stock_step(s, ab);
        }
    }
    return sum;
}

int main(void)
{
    /* one turn = 18 cycles = 72 edges, from every rest position */
    for (int start = 0; start < 4; start++) {
        for (int dir = -1; dir <= 1; dir += 2) {
            enc_quad_t q = {0};
            stock_t s = {0xFF, 0xFF, 0, 0};
            int pos = start, stock = 0;
            CHECK_EQ(enc_quad_step(&q, CW[start]), 0, "the first scan is no step");
            stock_step(&s, CW[start]);
            int fine = turn(&q, &s, &pos, dir * 72, 5, &stock);
            CHECK_EQ(fine, dir * 72, "fine steps a turn");
            CHECK_EQ(enc_quad_take_steps(&fine), dir * 36, "normal steps a turn");
            CHECK_EQ(fine, 0, "nothing left over");
            /* the stock decoder can be off by its first half step */
            int diff = stock - dir * 36;
            CHECK_EQ(diff >= -2 && diff <= 2, 1, "same direction and count as the stock decoding");
        }
    }

    /* there and back ends at 0 */
    {
        enc_quad_t q = {0};
        stock_t s = {0xFF, 0xFF, 0, 0};
        int pos = 0, stock = 0;
        enc_quad_step(&q, CW[0]);
        int sum = turn(&q, &s, &pos, 7, 3, &stock);
        sum += turn(&q, &s, &pos, -7, 3, &stock);
        CHECK_EQ(sum, 0, "there and back");
    }

    /* a bouncing contact adds nothing */
    {
        enc_quad_t q = {0};
        enc_quad_step(&q, 2);
        int sum = 0;
        for (int i = 0; i < 9; i++) {
            sum += enc_quad_step(&q, i % 2 ? 2 : 3);
        }
        CHECK_EQ(sum, 1, "bounce on one contact is one step");
    }

    /* a missed edge: counted in the direction of travel, ignored at rest */
    {
        enc_quad_t q = {0};
        enc_quad_step(&q, 2);
        CHECK_EQ(enc_quad_step(&q, 1), 0, "missed edge, direction unknown");
        CHECK_EQ(enc_quad_step(&q, 0), 1, "clockwise");
        CHECK_EQ(enc_quad_step(&q, 3), 2, "missed edge, clockwise");
        CHECK_EQ(enc_quad_step(&q, 2), -1, "counterclockwise");
        CHECK_EQ(enc_quad_step(&q, 1), -2, "missed edge, counterclockwise");
        for (int i = 0; i <= ENC_QUAD_RECENT_SCANS; i++) {
            CHECK_EQ(enc_quad_step(&q, 1), 0, "rest");
        }
        CHECK_EQ(enc_quad_step(&q, 2), 0, "missed edge after a rest");
    }

    /* normal steps keep the odd fine one, in both directions */
    {
        int fine = 1;
        CHECK_EQ(enc_quad_take_steps(&fine), 0, "half a step");
        CHECK_EQ(fine, 1, "kept");
        fine += 2;
        CHECK_EQ(enc_quad_take_steps(&fine), 1, "1.5 steps");
        CHECK_EQ(fine, 1, "half left");
        fine -= 4;
        CHECK_EQ(enc_quad_take_steps(&fine), -1, "-1.5 steps");
        CHECK_EQ(fine, -1, "minus half left");
    }

    if (g_fail) {
        printf("%d FAILED\n", g_fail);
        return 1;
    }
    printf("ALL PASSED\n");
    return 0;
}
