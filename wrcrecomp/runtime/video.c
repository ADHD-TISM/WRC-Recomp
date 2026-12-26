/* The game's videos (the intro, the menu backgrounds, still pictures): one coded picture in, 512x224 pixels out.
 *
 * The game keeps its videos as MPEG-2 intra pictures without headers: 448 macroblocks in a row, always with the
 * same settings (8-bit DC, linear quantiser steps, zigzag order, table B.14, the standard intra matrix). On the
 * PS2 fn 0x184180 sent one to the video chip (IPU) and waited; main.c's ee_hook calls video_picture instead, so
 * no part of the chip is modelled. Decoding follows ISO 13818-2. */
#include "rt.h"
#include "config.h"
#include <windows.h>
#include <math.h>

#define MB_COUNT 448                 /* 32 x 14 macroblocks, one after the other, 1024 bytes each */

typedef struct { const char *code; int v; } vlc_def;
/* lookup on the next 16 bits: (len << 16) | value, 0 = invalid */
static u32 lut_mbai[65536], lut_mbt[65536], lut_dcl[65536], lut_dcc[65536], lut_b14[65536];

#define V_EOB 0xffff
#define V_ESC 0xfffe
#define RL(r, l) (((r) << 8) | (l))
#define MB_QUANT 16

static const vlc_def t_mbai[] = {
    {"1",1},{"011",2},{"010",3},{"0011",4},{"0010",5},{"00011",6},{"00010",7},{"0000111",8},
    {"0000110",9},{"00001011",10},{"00001010",11},{"00001001",12},{"00001000",13},{"00000111",14},
    {"00000110",15},{"0000010111",16},{"0000010110",17},{"0000010101",18},{"0000010100",19},
    {"0000010011",20},{"0000010010",21},{"00000100011",22},{"00000100010",23},{"00000100001",24},
    {"00000100000",25},{"00000011111",26},{"00000011110",27},{"00000011101",28},{"00000011100",29},
    {"00000011011",30},{"00000011010",31},{"00000011001",32},{"00000011000",33},
    {"00000001000",0x23},   /* macroblock_escape */
    {"00000001111",0x22},   /* macroblock_stuffing (MPEG-1) */
    {0,0}};
static const vlc_def t_mbt[] = {{"1",0x01},{"01",0x11},{0,0}};
static const vlc_def t_dcl[] = {{"100",0},{"00",1},{"01",2},{"101",3},{"110",4},{"1110",5},{"11110",6},
    {"111110",7},{"1111110",8},{"11111110",9},{"111111110",10},{"111111111",11},{0,0}};
static const vlc_def t_dcc[] = {{"00",0},{"01",1},{"10",2},{"110",3},{"1110",4},{"11110",5},{"111110",6},
    {"1111110",7},{"11111110",8},{"111111110",9},{"1111111110",10},{"1111111111",11},{0,0}};
/* B.14 (sign bit not included) */
static const vlc_def t_b14[] = {
    {"10",V_EOB},{"11",RL(0,1)},{"011",RL(1,1)},{"0100",RL(0,2)},{"0101",RL(2,1)},{"00101",RL(0,3)},
    {"00111",RL(3,1)},{"00110",RL(4,1)},{"000110",RL(1,2)},{"000111",RL(5,1)},{"000101",RL(6,1)},
    {"000100",RL(7,1)},{"0000110",RL(0,4)},{"0000100",RL(2,2)},{"0000111",RL(8,1)},{"0000101",RL(9,1)},
    {"00100110",RL(0,5)},{"00100001",RL(0,6)},{"00100101",RL(1,3)},{"00100100",RL(3,2)},{"00100111",RL(10,1)},
    {"00100011",RL(11,1)},{"00100010",RL(12,1)},{"00100000",RL(13,1)},{"0000001010",RL(0,7)},
    {"0000001100",RL(1,4)},{"0000001011",RL(2,3)},{"0000001111",RL(4,2)},{"0000001001",RL(5,2)},
    {"0000001110",RL(14,1)},{"0000001101",RL(15,1)},{"0000001000",RL(16,1)},{"000000011101",RL(0,8)},
    {"000000011000",RL(0,9)},{"000000010011",RL(0,10)},{"000000010000",RL(0,11)},{"000000011011",RL(1,5)},
    {"000000010100",RL(2,4)},{"000000011100",RL(3,3)},{"000000010010",RL(4,3)},{"000000011110",RL(6,2)},
    {"000000010101",RL(7,2)},{"000000010001",RL(8,2)},{"000000011111",RL(17,1)},{"000000011010",RL(18,1)},
    {"000000011001",RL(19,1)},{"000000010111",RL(20,1)},{"000000010110",RL(21,1)},{"0000000011010",RL(0,12)},
    {"0000000011001",RL(0,13)},{"0000000011000",RL(0,14)},{"0000000010111",RL(0,15)},
    {"00000000011111",RL(0,16)},{"00000000011110",RL(0,17)},{"00000000011101",RL(0,18)},{"00000000011100",RL(0,19)},
    {"00000000011011",RL(0,20)},{"00000000011010",RL(0,21)},{"00000000011001",RL(0,22)},{"00000000011000",RL(0,23)},
    {"00000000010111",RL(0,24)},{"00000000010110",RL(0,25)},{"00000000010101",RL(0,26)},{"00000000010100",RL(0,27)},
    {"00000000010011",RL(0,28)},{"00000000010010",RL(0,29)},{"00000000010001",RL(0,30)},{"00000000010000",RL(0,31)},
    {"000000000011000",RL(0,32)},{"000000000010111",RL(0,33)},{"000000000010110",RL(0,34)},{"000000000010101",RL(0,35)},
    {"000000000010100",RL(0,36)},{"000000000010011",RL(0,37)},{"000000000010010",RL(0,38)},{"000000000010001",RL(0,39)},
    {"000000000010000",RL(0,40)},{"000000000011111",RL(1,8)},{"000000000011110",RL(1,9)},{"000000000011101",RL(1,10)},
    {"000000000011100",RL(1,11)},{"000000000011011",RL(1,12)},{"000000000011010",RL(1,13)},{"000000000011001",RL(1,14)},
    {"0000000000010011",RL(1,15)},{"0000000000010010",RL(1,16)},{"0000000000010001",RL(1,17)},{"0000000000010000",RL(1,18)},
    {"0000000000010100",RL(6,3)},{"0000000000011010",RL(11,2)},{"0000000000011001",RL(12,2)},{"0000000000011000",RL(13,2)},
    {"0000000000010111",RL(14,2)},{"0000000000010110",RL(15,2)},{"0000000000010101",RL(16,2)},{"0000000000011111",RL(27,1)},
    {"0000000000011110",RL(28,1)},{"0000000000011101",RL(29,1)},{"0000000000011100",RL(30,1)},{"0000000000011011",RL(31,1)},
    {"0000000010110",RL(1,6)},{"0000000010101",RL(1,7)},{"0000000010100",RL(2,5)},{"0000000010011",RL(3,4)},
    {"0000000010010",RL(5,3)},{"0000000010001",RL(9,2)},{"0000000010000",RL(10,2)},{"0000000011111",RL(22,1)},
    {"0000000011110",RL(23,1)},{"0000000011101",RL(24,1)},{"0000000011100",RL(25,1)},{"0000000011011",RL(26,1)},
    {"000001",V_ESC}, {0,0}};
static const u8 zigzag[64] = {
     0, 1, 8,16, 9, 2, 3,10,17,24,32,25,18,11, 4, 5,12,19,26,33,40,48,41,34,27,20,13, 6, 7,14,21,28,
    35,42,49,56,57,50,43,36,29,22,15,23,30,37,44,51,58,59,52,45,38,31,39,46,53,60,61,54,47,55,62,63 };
/* the standard intra matrix, zigzag order: the one the game loads (0x21cd70) */
static const u8 intra_q[64] = {
     8,16,16,19,16,19,22,22,22,22,22,22,26,24,26,27,27,27,26,26,26,26,27,27,27,29,29,29,34,34,34,29,
    29,29,27,27,29,29,32,32,34,34,37,38,37,35,35,34,35,38,38,40,40,40,48,48,46,46,56,56,58,69,69,83 };
static double idct_c[8][8];          /* [frequency][position] */

static void vlc_build(u32 *lut, const vlc_def *t) {
    for (; t->code; t++) {
        int len = 0; u32 code = 0;
        for (const char *c = t->code; *c; c++) { code = code << 1 | (*c == '1'); len++; }
        u32 lo = code << (16 - len), n = 1u << (16 - len);
        for (u32 k = 0; k < n; k++) {
            if (lut[lo + k]) LOG("video: code %s overlaps\n", t->code);
            lut[lo + k] = (u32)len << 16 | (u16)t->v;
        }
    }
}

void video_init(void) {
    vlc_build(lut_mbai, t_mbai); vlc_build(lut_mbt, t_mbt);
    vlc_build(lut_dcl, t_dcl); vlc_build(lut_dcc, t_dcc); vlc_build(lut_b14, t_b14);
    for (int x = 0; x < 8; x++)
        for (int u = 0; u < 8; u++)
            idct_c[u][x] = (u ? 0.5 : 0.5 / sqrt(2.0)) * cos((2 * x + 1) * u * M_PI / 16.0);
}

/* ---- bit reader: bits past the end read as 0; the coefficient and macroblock tables
 * have no all-zero code, so decoding stops there ---- */
typedef struct { const u8 *p; u32 len, pos; } bits_t;   /* len in bytes, pos in bits */

static u32 peek(const bits_t *b, int n) {               /* 1 <= n <= 32 */
    u32 at = b->pos >> 3; u64 v = 0;
    if (at + 8 <= b->len) { memcpy(&v, b->p + at, 8); v = __builtin_bswap64(v); }
    else for (u32 k = 0; k < 8; k++) v = v << 8 | (at + k < b->len ? b->p[at + k] : 0);
    return (u32)((v << (b->pos & 7)) >> (64 - n));
}
static u32 bits(bits_t *b, int n) { u32 v = peek(b, n); b->pos += n; return v; }
static int vlc(bits_t *b, const u32 *lut) {             /* -1: not a code */
    u32 e = lut[peek(b, 16)];
    b->pos += e >> 16;
    return e ? (int)(e & 0xffff) : -1;
}

/* ---- one block ---- */
/* the coefficients of one block, dequantised, in raster order; 0 = damaged data */
static int read_block(bits_t *b, s32 *blk, int *dc_pred, const u32 *lut_dc, int qs) {
    memset(blk, 0, 64 * sizeof *blk);
    int sz = vlc(b, lut_dc);
    if (sz < 0) return 0;
    if (sz) {
        int diff = (int)bits(b, sz);
        if (!(diff >> (sz - 1))) diff -= (1 << sz) - 1;
        *dc_pred += diff;
    }
    blk[0] = *dc_pred * 8;
    int sum = blk[0];
    for (int i = 1;; i++) {
        int e = vlc(b, lut_b14), run, level, neg;
        if (e < 0) return 0;
        if (e == V_EOB) break;
        if (e == V_ESC) {
            run = (int)bits(b, 6);
            level = (s32)(bits(b, 12) << 20) >> 20;
            neg = level < 0; if (neg) level = -level;
        } else { run = e >> 8; level = e & 0xff; neg = (int)bits(b, 1); }
        i += run;
        if (i > 63) return 0;
        int v = level * intra_q[i] * qs / 16;
        if (v > 2047 + neg) v = 2047 + neg;
        blk[zigzag[i]] = neg ? -v : v;
        sum += neg ? -v : v;
    }
    if (!(sum & 1)) blk[63] ^= 1;    /* mismatch control */
    return 1;
}

static u8 clamp8(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

static void idct(const s32 *in, u8 *out, int stride) {
    double t[8][8]; int used = 0;    /* rows with a coefficient in them */
    for (int v = 0; v < 8; v++) {
        double r[8] = { 0 };
        for (int u = 0; u < 8; u++) {
            double c = in[v * 8 + u];
            if (c == 0) continue;
            used |= 1 << v;
            for (int x = 0; x < 8; x++) r[x] += idct_c[u][x] * c;
        }
        memcpy(t[v], r, sizeof r);
    }
    for (int y = 0; y < 8; y++) {
        double r[8] = { 0 };
        for (int v = 0; v < 8; v++)
            if (used >> v & 1) for (int x = 0; x < 8; x++) r[x] += idct_c[v][y] * t[v][x];
        for (int x = 0; x < 8; x++) out[y * stride + x] = clamp8((int)floor(r[x] + 0.5));
    }
}

static void to_rgb(const u8 *y, const u8 *cb, const u8 *cr, u32 *out) {
    for (int k = 0; k < 256; k++) {
        int c = (k >> 5) * 8 + ((k & 15) >> 1), Y = 298 * (y[k] - 16) + 128, U = cb[c] - 128, V = cr[c] - 128;
        out[k] = clamp8((Y + 409 * V) >> 8) | clamp8((Y - 100 * U - 208 * V) >> 8) << 8
               | clamp8((Y + 516 * U) >> 8) << 16 | 0x80000000u;
    }
}

/* ---- one picture ---- */
/* Returns the number of macroblocks written to out (room for MB_COUNT * 256 pixels). planes, if not NULL: also as
 * brightness 512 x 224, then the two colour planes 256 x 112. */
int video_decode(const u8 *src, u32 len, u32 *out, u8 *planes) {
    bits_t b = { src, len, 0 };
    int dc[3] = { 128, 128, 128 }, q = 1;
    for (int n = 0; n < MB_COUNT; n++) {
        if (n) {                     /* an address increment before every macroblock but the first */
            int v;
            if (peek(&b, 23) == 0) return n;   /* a start code or the end of the data */
            do v = vlc(&b, lut_mbai); while (v == 0x22 || v == 0x23);
            if (v < 0) return n;
        }
        int type = vlc(&b, lut_mbt);
        if (type < 0) return n;
        if (type & MB_QUANT) q = (int)bits(&b, 5);
        u8 y[256], c[2][64]; s32 blk[64];
        for (int k = 0; k < 6; k++) {
            int cc = k < 4 ? 0 : k - 3;
            if (!read_block(&b, blk, &dc[cc], cc ? lut_dcc : lut_dcl, q * 2)) return n;
            if (cc) idct(blk, c[cc - 1], 8);
            else    idct(blk, y + (k >> 1) * 128 + (k & 1) * 8, 16);
        }
        to_rgb(y, c[0], c[1], out + n * 256);
        if (planes) {
            int mx = n & 31, my = n >> 5;
            for (int k = 0; k < 16; k++) memcpy(planes + (my * 16 + k) * 512 + mx * 16, y + k * 16, 16);
            for (int p = 0; p < 2; p++) for (int k = 0; k < 8; k++) memcpy(planes + 512 * 224 + p * 256 * 112 + (my * 8 + k) * 256 + mx * 8, c[p] + k * 8, 8);
        }
    }
    return MB_COUNT;
}

/* ---- sharp videos (videos = sharp) ----
 * The films were made for an interlaced television: every other picture holds the lines between those of the one
 * before it. The PS2 showed them half a line apart; on a PC, one over the other, half the detail is lost and the
 * picture shakes. video_hires puts two of them together (512 x 448), one picture late because the partner may be
 * the next one, and enlarges the result to VIDEO_W x VIDEO_H.
 * The game's thread fills the ring, the graphics thread reads it; that one is 2 frames behind at most. */
#define RING 16
typedef struct {
    int start;                       /* the first of a film: no partner before it */
    int alt;                         /* changes with every picture: which of the two kinds, if not which way round */
    u8 y[224][512], c[2][112][256];  /* one after the other: video_decode's planes */
    u32 sample[14][512];             /* line 8 of every macroblock row, as the game uploads it */
} field_t;
static field_t ring[RING];
static volatile u32 newest;          /* pictures put in, the last one in ring[newest % RING] */

/* the picture decoded into the ring's next place counts from here; rgba: the same as the game gets it */
static void ring_put(const u32 *rgba, u32 which) {
    static u64 last_frame;
    int start = !newest || g_frame - last_frame > 3; last_frame = g_frame;
    /* shown twice (its bytes may differ): the two kinds go on from the last different picture */
    if (!start && !memcmp(ring[newest % RING].y, ring[(newest + 1) % RING].y, 512 * 224 + 2 * 256 * 112)) return;
    field_t *f = &ring[(newest + 1) % RING];
    f->start = start; f->alt = start ? (int)(which & 1) : !ring[newest % RING].alt;
    for (int r = 0; r < 14; r++)
        for (int m = 0; m < 32; m++) memcpy(&f->sample[r][m * 16], rgba + ((r * 32 + m) * 16 + 8) * 16, 64);
    __atomic_store_n(&newest, newest + 1, __ATOMIC_RELEASE);
}

/* how badly u (upper lines) and l (lines between) fit together */
static u32 misfit(const field_t *u, const field_t *l) {
    u32 sum = 0;
    for (int y = 0; y < 223; y++) {
        const u8 *a = u->y[y], *b = u->y[y + 1], *p = l->y[y], *q = l->y[y + 1]; u32 s = 0;
        for (int x = 0; x < 512; x++) { int d = 2 * p[x] - a[x] - b[x], e = 2 * b[x] - p[x] - q[x]; s += (u32)((d < 0 ? -d : d) + (e < 0 ? -e : e)); }
        sum += s;
    }
    return sum;
}

static u8 woven[448][512];
/* cur's lines and between them those of other, or where that moved (or without one) the mean of cur's */
static void weave(const field_t *cur, const field_t *other, int upper) {
    for (int y = 0; y < 224; y++) memcpy(woven[2 * y + !upper], cur->y[y], 512);
    for (int y = 0; y < 224; y++) {
        int above = upper ? y : y - 1;
        const u8 *a = cur->y[above < 0 ? 0 : above], *b = cur->y[above + 1 > 223 ? 223 : above + 1]; u8 *o = woven[2 * y + upper];
        if (!other) { for (int x = 0; x < 512; x++) o[x] = (u8)((a[x] + b[x] + 1) >> 1); continue; }
        /* an edge that moved a little stands out on two or more of other's lines in a row: held to the lines around
           it (a thin line that is really there stands out on one only) */
        const u8 *p = other->y[y], *pu = other->y[y ? y - 1 : 0], *pd = other->y[y < 223 ? y + 1 : 223];
        const u8 *aa = cur->y[above < 1 ? 0 : above - 1], *bb = cur->y[above + 2 > 223 ? 223 : above + 2];
        for (int x = 0; x < 512; x++) {
            int hi = a[x] > b[x] ? a[x] : b[x], lo = a[x] < b[x] ? a[x] : b[x];
            int hu = a[x] > aa[x] ? a[x] : aa[x], lu = a[x] < aa[x] ? a[x] : aa[x], hd = b[x] > bb[x] ? b[x] : bb[x], ld = b[x] < bb[x] ? b[x] : bb[x];
            int out = (p[x] > hi + 6) & ((pu[x] > hu + 6) | (pd[x] > hd + 6)), in = (p[x] < lo - 6) & ((pu[x] < lu - 6) | (pd[x] < ld - 6));
            o[x] = (u8)(out ? hi : in ? lo : p[x]);
        }
    }
    if (!other) return;
    for (int by = 0; by < 224; by += 8) {   /* 16 x 8 pieces whose lines go in and out like a comb: other shows another moment */
        u16 comb[32] = { 0 };
        for (int y = by; y < by + 8; y++) {
            int l = 2 * y + upper;
            if (l < 1 || l > 445) continue;
            const u8 *a = woven[l - 1], *p = woven[l], *b = woven[l + 1], *q = woven[l + 2];
            for (int m = 0; m < 32; m++) {
                int n = 0;
                for (int x = m * 16; x < m * 16 + 16; x++) {
                    int d = p[x] - a[x], e = p[x] - b[x], f = q[x] - b[x];
                    n += ((d > 16) & (e > 16) & (f > 16)) | ((d < -16) & (e < -16) & (f < -16));
                }
                comb[m] += (u16)n;
            }
        }
        for (int m = 0; m < 32; m++) if (comb[m] > 12)
            for (int y = by; y < by + 8; y++) {
                int l = 2 * y + upper; const u8 *a = woven[l ? l - 1 : 1], *b = woven[l < 447 ? l + 1 : 446];
                for (int x = m * 16; x < m * 16 + 16; x++) woven[l][x] = (u8)((a[x] + b[x] + 1) >> 1);
            }
    }
}

/* colour line for output line r: s16 x 8, 256 wide. Colour line k of a picture lies at frame line 4k + 1 (+ 1: lines between) */
static void chroma_line(const field_t *f, int upper, int pl, int r, s16 *o) {
    int at = 2 * r - 5 - (upper ? 0 : 4) + 0, k, w;   /* in 1/16 of a colour line: ((r + 0.5) / 2 - 0.5 - 1 - !upper) / 4 */
    k = at >> 4; w = at & 15;
    const u8 *a = f->c[pl][k < 0 ? 0 : k > 111 ? 111 : k], *b = f->c[pl][k + 1 < 0 ? 0 : k + 1 > 111 ? 111 : k + 1];
    for (int x = 0; x < 256; x++) o[x] = (s16)((a[x] * (16 - w) + b[x] * w) >> 1);
}

static u32 hires[VIDEO_H * VIDEO_W];
/* sharp enlargement: Catmull-Rom at a quarter from the nearer line or pixel, in 1/64: fits 16 bits, 8 pixels at a time */
#define CR(a, b, c, d) ((s16)((s16)(55 * (b) + 15 * (c) - 4 * (a) - 2 * (d) + 32) >> 6))
static void enlarge(const field_t *cur, const field_t *other, int upper) {
    s16 U[2][VIDEO_W];
    for (int r = 0; r < VIDEO_H; r++) {
        int mid = r >> 1, dir = r & 1 ? 1 : -1; const u8 *t[4];
        for (int k = 0; k < 4; k++) { int l = mid + dir * (k - 1); t[k] = woven[l < 0 ? 0 : l > 447 ? 447 : l]; }
        s16 v[512 + 4], Y[VIDEO_W];
        for (int x = 0; x < 512; x++) v[x + 2] = CR(t[0][x], t[1][x], t[2][x], t[3][x]);
        v[0] = v[1] = v[2]; v[514] = v[515] = v[513];
        for (int x = 0; x < 512; x++) { Y[2 * x] = CR(v[x + 3], v[x + 2], v[x + 1], v[x]); Y[2 * x + 1] = CR(v[x + 1], v[x + 2], v[x + 3], v[x + 4]); }
        if (!(r & 1)) for (int p = 0; p < 2; p++) {   /* colour: 112 lines a picture, so one for two output lines will do */
            s16 c[256 + 2], e[256];
            chroma_line(cur, upper, p, r, c + 1);
            if (other) { chroma_line(other, !upper, p, r, e); for (int x = 0; x < 256; x++) c[x + 1] = (s16)((s16)(c[x + 1] + e[x]) >> 1); }
            c[0] = c[1]; c[257] = c[256];
            for (int x = 0; x < 256; x++) {
                U[p][4 * x] = (s16)((s16)(3 * c[x] + 5 * c[x + 1]) >> 3); U[p][4 * x + 1] = (s16)((s16)(c[x] + 7 * c[x + 1]) >> 3);
                U[p][4 * x + 2] = (s16)((s16)(7 * c[x + 1] + c[x + 2]) >> 3); U[p][4 * x + 3] = (s16)((s16)(5 * c[x + 1] + 3 * c[x + 2]) >> 3);
            }
        }
        u32 *o = hires + (size_t)r * VIDEO_W;
        for (int x = 0; x < VIDEO_W; x++) {   /* to_rgb in 16-bit steps, 3 bits below the point */
            s16 yy = Y[x] < 0 ? 0 : Y[x] > 255 ? 255 : Y[x];
            s16 l = (s16)((s16)((yy - 16) * 128) * 4768 >> 16), cb = (s16)((U[0][x] - 1024) * 16), cr = (s16)((U[1][x] - 1024) * 16);
            s16 R = (s16)((s16)(l + (s16)(cr * 6544 >> 16) + 4) >> 3), B = (s16)((s16)(l + (s16)(cb * 8256 >> 16) + 4) >> 3);
            s16 G = (s16)((s16)(l - (s16)(cb * 1600 >> 16) - (s16)(cr * 3328 >> 16) + 4) >> 3);
            R = R < 0 ? 0 : R > 255 ? 255 : R; G = G < 0 ? 0 : G > 255 ? 255 : G; B = B < 0 ? 0 : B > 255 ? 255 : B;
            u16 lo = (u16)(R | G << 8), hi = (u16)(B | 0x8000);
            o[x] = lo | (u32)hi << 16;
        }
    }
}

/* The picture to draw in place of the uploaded one, whose line 8 of every macroblock row is in sample. NULL: not a
 * known one. *fresh: it differs from the last call's. Graphics thread. */
const u32 *video_hires(const u32 (*sample)[512], int *fresh) {
    static u32 shown, judged; static int own, repeats, phase, sure;   /* phase: which kind has the upper lines; sure: how well proved */
    u32 n = __atomic_load_n(&newest, __ATOMIC_ACQUIRE), k = n;
    while (k && n - k < 8 && memcmp(ring[k % RING].sample, sample, sizeof ring[0].sample)) k--;
    *fresh = 0;
    if (!k || n - k >= 8) return NULL;
    if (k == shown && (own || ++repeats < 4)) return hires;   /* a film's repeated picture: this one again too */
    if (k < judged || k - judged > 4) judged = k - 1;
    for (u32 j = judged + 1; j <= k; j++) {   /* two that fit clearly better one way round say which has the upper lines */
        const field_t *b = &ring[j % RING], *a = &ring[(j - 1) % RING];
        if (b->start) { phase = 0; sure = 2; continue; }
        u32 ab = misfit(a, b), ba = misfit(b, a);
        if (ab > ba - ba / 4 && ba > ab - ab / 4) continue;
        if ((a->alt ^ phase) == (ab < ba)) { if (sure < 6) sure++; }
        else if (--sure < 0) { phase ^= 1; sure = 2; }
    }
    judged = k;
    /* the one before k, whose partner may be k; k itself for a film's first and once the picture stands still */
    own = k == shown || ring[k % RING].start; repeats = 0;
    u32 c = own ? k : k - 1; const field_t *cur = &ring[c % RING], *other = NULL; int upper = cur->alt ^ phase; u32 best = ~0u;
    for (int d = -1; d <= 1; d += 2) {
        if (d > 0 && c == k) break;
        if ((d < 0 ? cur : &ring[(c + 1) % RING])->start || c + d == 0) continue;
        const field_t *o = &ring[(c + d) % RING];
        u32 fit = upper ? misfit(cur, o) : misfit(o, cur), swapped = upper ? misfit(o, cur) : misfit(cur, o);
        if (fit < best && fit <= swapped + swapped / 4) { best = fit; other = o; }
    }
    shown = k; *fresh = 1;
    weave(cur, other, upper);
    enlarge(cur, other, upper);
    return hires;
}

static u64 n_pictures, n_damaged; static s64 t_sum, t_max;

/* The hooked fn 0x184180(buffers, data, size, which of the two pictures). */
void video_picture(u32 obj, u32 data, s32 size, u32 which) {
    if (size > 0) {                  /* whole 16-byte units, as the PS2's transfer took them */
        u32 src = data & 0x01fffff0u, len = ((u32)size + 15) & ~15u, out = (mr32(obj + 4) & 0x01ffffffu) + (which & 1) * (MB_COUNT * 1024);
        if (len > (32u << 20) || src + len > (32u << 20) || out + MB_COUNT * 1024 > (32u << 20) || (out & 3))
            { static int once; if (!once++) LOG("video: a picture outside memory: data %08x size %d out %08x\n", data, size, out); }
        else {
            LARGE_INTEGER a, z; QueryPerformanceCounter(&a);
            int n = video_decode(ee_ram + src, len, (u32 *)(ee_ram + out), g_cfg.videos_sharp ? ring[(newest + 1) % RING].y[0] : NULL);
            if (g_cfg.videos_sharp && n == MB_COUNT) ring_put((const u32 *)(ee_ram + out), which);
            QueryPerformanceCounter(&z);
            s64 t = z.QuadPart - a.QuadPart; t_sum += t; if (t > t_max) t_max = t;
            n_pictures++;
            if (n < MB_COUNT && !n_damaged++) LOG("video: picture at %08x (%d bytes) stops at block %d of %d; logged once\n", data, size, n, MB_COUNT);
        }
    }
    mw32(mr32(GW(28) - 31364) + 8140 + 20, mr32(obj + 4));   /* fn 0x161b20: the picture to show */
}

void video_stats(void) {
    LARGE_INTEGER f; QueryPerformanceFrequency(&f);
    LOG("video: %llu pictures, %llu damaged, %.2f ms each, longest %.2f ms\n", (unsigned long long)n_pictures, (unsigned long long)n_damaged,
        n_pictures ? t_sum * 1e3 / f.QuadPart / n_pictures : 0.0, t_max * 1e3 / f.QuadPart);
}
