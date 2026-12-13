/* HD textures. textures\dump\<hash>.png: every different texture the game draws, written once
 * (wrc.ini texture_dump = 1). textures\pack\<hash>.png: a replacement, 2, 4 or 8 times the size, drawn
 * in the original's place (texture_pack = 1, the default; without the folder nothing changes). The hash
 * is of the decoded pixels and the size, so another palette is another picture.
 *
 * A PNG's alpha is the texture's alpha as the game stores it, with no conversion (most textures are
 * 255 throughout; on the GS 128 already means opaque in blending).
 *
 * PNG files are read on a worker thread (Windows Imaging Component), mip levels made there; the
 * graphics thread uploads. The original is drawn until then. */
#include "rt.h"
#include "config.h"
#include "texpack.h"
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <objbase.h>
#include <wincodec.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define DUMP_DIR "textures\\dump"
#define PACK_DIR "textures\\pack"
#define MAX_PACK 65536
#define MAX_LOADED 400          /* each takes up to 7 images; gs_vk.c has 4096 */
#define MAX_WAITING (256u << 20)     /* bytes of pictures read but not yet uploaded: the worker waits (Codex) */
#define UPLOAD_PER_FRAME (2u << 20)   /* bytes: past this, no more this frame (so at most 1 large picture, not a long frame) */

enum { P_IDLE, P_QUEUED, P_READY, P_LOADED, P_BAD };
typedef struct {
    u64 hash;
    volatile LONG state;
    int w, h, levels;           /* of the replacement */
    u32 *pix[7];                /* P_READY: the levels, waiting for upload */
    u32 orig_w, orig_h;         /* the texture that asked */
    texrep rep;
    u64 used;                   /* present number of the last draw */
    u64 retry;                  /* a failed upload: not asked for again before this present */
    size_t bytes;
} item;

static item *items; static int n_items;
static int want_dump, inited, n_loaded;
static size_t loaded_bytes;
static u64 frame_no;
static volatile LONG64 waiting_bytes;
static size_t uploaded_this_frame, peak_bytes; static unsigned n_uploads, n_evicts;
static SRWLOCK q_lock = SRWLOCK_INIT; static CONDITION_VARIABLE q_cv = CONDITION_VARIABLE_INIT;
static item *queue[512]; static int q_head, q_tail;

/* ---- PNG through WIC ----------------------------------------------------------------- */
static IWICImagingFactory *factory(void) {
    static __thread IWICImagingFactory *f; static __thread int tried;
    if (!tried) {
        tried = 1;
        CoInitializeEx(NULL, COINIT_MULTITHREADED);   /* a thread that already chose apartment keeps it */
        if (FAILED(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory, (void **)&f))) {
            f = NULL; LOG("textures: no Windows imaging component: PNG files cannot be read or written\n");
        }
    }
    return f;
}
static void swap_rb(u32 *p, size_t n) { for (size_t i = 0; i < n; i++) { u32 v = p[i]; p[i] = (v & 0xff00ff00u) | (v >> 16 & 0xff) | (v & 0xff) << 16; } }

static u32 *png_read(const char *path, int *w, int *h) {
    IWICImagingFactory *f = factory(); if (!f) return NULL;
    wchar_t wpath[MAX_PATH]; if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, wpath, MAX_PATH)) return NULL;
    IWICBitmapDecoder *dec = NULL; IWICBitmapFrameDecode *fr = NULL; IWICFormatConverter *cv = NULL; u32 *pix = NULL;
    UINT W = 0, H = 0;
    if (SUCCEEDED(IWICImagingFactory_CreateDecoderFromFilename(f, wpath, NULL, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec)) &&
        SUCCEEDED(IWICBitmapDecoder_GetFrame(dec, 0, &fr)) && SUCCEEDED(IWICImagingFactory_CreateFormatConverter(f, &cv)) &&
        SUCCEEDED(IWICFormatConverter_Initialize(cv, (IWICBitmapSource *)fr, &GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, NULL, 0.0, WICBitmapPaletteTypeCustom)) &&
        SUCCEEDED(IWICFormatConverter_GetSize(cv, &W, &H)) && W && H && W <= 4096 && H <= 4096) {
        pix = malloc((size_t)W * H * 4);
        if (pix && FAILED(IWICFormatConverter_CopyPixels(cv, NULL, W * 4, W * H * 4, (BYTE *)pix))) { free(pix); pix = NULL; }
    }
    if (cv) IWICFormatConverter_Release(cv);
    if (fr) IWICBitmapFrameDecode_Release(fr);
    if (dec) IWICBitmapDecoder_Release(dec);
    if (pix) { swap_rb(pix, (size_t)W * H); *w = (int)W; *h = (int)H; }
    return pix;
}

/* rgba is changed (to the file's byte order); written aside, then renamed: never a half file under the name */
static int png_write(const char *path, u32 *rgba, u32 w, u32 h) {
    IWICImagingFactory *f = factory(); if (!f) return 0;
    char tmp[MAX_PATH + 8]; snprintf(tmp, sizeof tmp, "%s.new", path);
    wchar_t wtmp[MAX_PATH + 8]; if (!MultiByteToWideChar(CP_UTF8, 0, tmp, -1, wtmp, MAX_PATH + 8)) return 0;
    IWICStream *st = NULL; IWICBitmapEncoder *enc = NULL; IWICBitmapFrameEncode *fr = NULL; int ok = 0;
    WICPixelFormatGUID fmt = GUID_WICPixelFormat32bppBGRA;
    swap_rb(rgba, (size_t)w * h);
    if (SUCCEEDED(IWICImagingFactory_CreateStream(f, &st)) && SUCCEEDED(IWICStream_InitializeFromFilename(st, wtmp, GENERIC_WRITE)) &&
        SUCCEEDED(IWICImagingFactory_CreateEncoder(f, &GUID_ContainerFormatPng, NULL, &enc)) &&
        SUCCEEDED(IWICBitmapEncoder_Initialize(enc, (IStream *)st, WICBitmapEncoderNoCache)) &&
        SUCCEEDED(IWICBitmapEncoder_CreateNewFrame(enc, &fr, NULL)) && SUCCEEDED(IWICBitmapFrameEncode_Initialize(fr, NULL)) &&
        SUCCEEDED(IWICBitmapFrameEncode_SetSize(fr, w, h)) && SUCCEEDED(IWICBitmapFrameEncode_SetPixelFormat(fr, &fmt)) &&
        IsEqualGUID(&fmt, &GUID_WICPixelFormat32bppBGRA) &&
        SUCCEEDED(IWICBitmapFrameEncode_WritePixels(fr, h, w * 4, w * h * 4, (BYTE *)rgba)) &&
        SUCCEEDED(IWICBitmapFrameEncode_Commit(fr)) && SUCCEEDED(IWICBitmapEncoder_Commit(enc))) ok = 1;
    if (fr) IWICBitmapFrameEncode_Release(fr);
    if (enc) IWICBitmapEncoder_Release(enc);
    if (st) IWICStream_Release(st);
    if (ok) ok = MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING) != 0;
    if (!ok) DeleteFileA(tmp);
    return ok;
}

/* ---- the worker ----------------------------------------------------------------------- */
/* half size: each pixel the mean of 4, colours weighted by alpha so clear pixels do not darken edges */
static u32 *half(const u32 *s, int w, int h) {
    int hw = w / 2, hh = h / 2;
    u32 *d = malloc((size_t)hw * hh * 4);
    if (!d) return NULL;
    for (int y = 0; y < hh; y++) for (int x = 0; x < hw; x++) {
        u32 p[4] = { s[2 * y * w + 2 * x], s[2 * y * w + 2 * x + 1], s[(2 * y + 1) * w + 2 * x], s[(2 * y + 1) * w + 2 * x + 1] };
        u32 a = 0, c[3] = { 0, 0, 0 };
        for (int k = 0; k < 4; k++) { u32 pa = p[k] >> 24; a += pa; for (int j = 0; j < 3; j++) c[j] += (p[k] >> 8 * j & 0xff) * (pa + 1); }
        u32 v = ((a + 2) / 4) << 24;
        for (int j = 0; j < 3; j++) v |= (c[j] / (a + 4)) << 8 * j;
        d[y * hw + x] = v;
    }
    return d;
}

static void load_item(item *it) {
    char path[MAX_PATH]; snprintf(path, sizeof path, PACK_DIR "\\%016llx.png", (unsigned long long)it->hash);
    int w = 0, h = 0; u32 *pix = png_read(path, &w, &h);
    if (!pix) { LOG("textures: cannot read %s\n", path); InterlockedExchange(&it->state, P_BAD); return; }
    int K = it->orig_w ? w / (int)it->orig_w : 0;
    if ((K != 2 && K != 4 && K != 8) || w != (int)it->orig_w * K || h != (int)it->orig_h * K) {
        LOG("textures: %s is %dx%d; it must be 2, 4 or 8 times %ux%u\n", path, w, h, it->orig_w, it->orig_h);
        free(pix); InterlockedExchange(&it->state, P_BAD); return;
    }
    it->w = w; it->h = h; it->rep.K = K;
    it->pix[0] = pix; it->levels = 1; it->bytes = (size_t)w * h * 4;
    for (int lw = w, lh = h; it->levels < 7 && lw >= 8 && lh >= 8; lw /= 2, lh /= 2) {
        u32 *d = half(it->pix[it->levels - 1], lw, lh);
        if (!d) break;
        it->pix[it->levels++] = d; it->bytes += (size_t)(lw / 2) * (lh / 2) * 4;
    }
    InterlockedExchangeAdd64(&waiting_bytes, (LONG64)it->bytes);
    InterlockedExchange(&it->state, P_READY);
}

static DWORD WINAPI worker(void *arg) {
    (void)arg;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    for (;;) {
        AcquireSRWLockExclusive(&q_lock);
        while (q_head == q_tail) SleepConditionVariableSRW(&q_cv, &q_lock, INFINITE, 0);
        item *it = queue[q_tail++ & 511];
        ReleaseSRWLockExclusive(&q_lock);
        while (waiting_bytes > (LONG64)MAX_WAITING) Sleep(10);   /* texpack_frame drops what nothing draws */
        load_item(it);
    }
    return 0;
}

/* ---- the graphics thread -------------------------------------------------------------- */
static int by_hash(const void *a, const void *b) { u64 x = ((const item *)a)->hash, y = ((const item *)b)->hash; return x < y ? -1 : x > y; }

static void scan(void) {
    WIN32_FIND_DATAA fd;
    HANDLE f = FindFirstFileA(PACK_DIR "\\*.png", &fd);
    if (f == INVALID_HANDLE_VALUE) return;
    items = calloc(MAX_PACK, sizeof *items);
    if (!items) { FindClose(f); return; }
    do {
        char *end; u64 hash = strtoull(fd.cFileName, &end, 16);
        if (end - fd.cFileName != 16 || n_items >= MAX_PACK) continue;
        if (_stricmp(end, ".png")) continue;
        items[n_items++].hash = hash;
    } while (FindNextFileA(f, &fd));
    FindClose(f);
    qsort(items, (size_t)n_items, sizeof *items, by_hash);
}

static void stats(void) { LOG("textures: %u pictures loaded, %u dropped for the memory limit, %.0f MB at most\n", n_uploads, n_evicts, peak_bytes / 1048576.0); }

static void init(void) {
    inited = 1;
    want_dump = g_cfg.texture_dump;
    if (want_dump) { CreateDirectoryA("textures", NULL); CreateDirectoryA(DUMP_DIR, NULL); LOG("textures: dumping to %s\n", DUMP_DIR); }
    if (g_cfg.texture_pack) scan();
    if (n_items) {
        HANDLE t = CreateThread(NULL, 0, worker, NULL, 0, NULL);
        if (t) { CloseHandle(t); atexit(stats); LOG("textures: %d pictures in %s\n", n_items, PACK_DIR); }
        else n_items = 0;
    }
}

int texpack_active(void) { if (!inited) init(); return want_dump || n_items; }

u64 texpack_hash(const u32 *pix, u32 w, u32 h) {
    u64 x = 0xcbf29ce484222325ull ^ ((u64)w << 32 | h);
    for (size_t i = 0; i < (size_t)w * h; i++) { x ^= pix[i]; x *= 0x100000001b3ull; x ^= x >> 29; }
    return x ? x : 1;
}

void texpack_dump(u64 hash, const u32 *pix, u32 w, u32 h) {
    static u64 *seen; static u32 n;
    if (!want_dump) return;
    if (!seen) seen = calloc(1 << 16, sizeof *seen);
    if (!seen || n >= 48000) return;
    u32 k = (u32)(hash >> 24) & 0xffff;
    while (seen[k]) { if (seen[k] == hash) return; k = (k + 1) & 0xffff; }
    seen[k] = hash; n++;
    char path[MAX_PATH]; snprintf(path, sizeof path, DUMP_DIR "\\%016llx.png", (unsigned long long)hash);
    if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) return;   /* from an earlier run */
    u32 *out = malloc((size_t)w * h * 4);
    if (!out) return;
    memcpy(out, pix, (size_t)w * h * 4);   /* png_write reorders its argument */
    if (!png_write(path, out, w, h)) { static int told; if (told++ < 3) LOG("textures: cannot write %s\n", path); }
    free(out);
}

static void unload(item *it) {
    for (int i = 0; i < 7; i++) if (it->rep.lv[i]) { dev_tex_free(it->rep.lv[i]); it->rep.lv[i] = 0; }
    n_loaded--; loaded_bytes -= it->bytes;
    InterlockedExchange(&it->state, P_IDLE);
}
static void drop_pixels(item *it) { for (int i = 0; i < 7; i++) { free(it->pix[i]); it->pix[i] = NULL; } }

static int upload(item *it) {
    for (int i = 0; i < it->levels; i++) {
        it->rep.lv[i] = dev_tex_new(it->w >> i, it->h >> i, DF_RGBA8);
        if (!it->rep.lv[i]) { while (i--) { dev_tex_free(it->rep.lv[i]); it->rep.lv[i] = 0; } return 0; }
        dev_tex_upload(it->rep.lv[i], 0, 0, it->w >> i, it->h >> i, it->pix[i]);
    }
    it->rep.levels = it->levels;
    n_loaded++; loaded_bytes += it->bytes; uploaded_this_frame += it->bytes; n_uploads++;
    if (loaded_bytes > peak_bytes) peak_bytes = loaded_bytes;
    return 1;
}

const texrep *texpack_get(u64 hash, u32 w, u32 h) {
    if (!n_items) return NULL;
    item key; key.hash = hash;
    item *it = bsearch(&key, items, (size_t)n_items, sizeof *items, by_hash);
    if (!it) return NULL;
    it->used = frame_no;
    LONG s = it->state;
    if (s == P_LOADED) return it->orig_w == w && it->orig_h == h ? &it->rep : NULL;
    if (s == P_IDLE && frame_no >= it->retry) {
        it->orig_w = w; it->orig_h = h;
        AcquireSRWLockExclusive(&q_lock);
        if (q_head - q_tail < 512) { it->state = P_QUEUED; queue[q_head++ & 511] = it; WakeConditionVariable(&q_cv); }
        ReleaseSRWLockExclusive(&q_lock);
    } else if (s == P_READY && n_loaded < MAX_LOADED && uploaded_this_frame < UPLOAD_PER_FRAME) {
        int ok = upload(it);
        drop_pixels(it);
        InterlockedExchangeAdd64(&waiting_bytes, -(LONG64)it->bytes);
        /* out of graphics memory, perhaps only for now: try again in 10 s (Codex) */
        if (!ok) it->retry = frame_no + 600;
        InterlockedExchange(&it->state, ok ? P_LOADED : P_IDLE);
        if (ok && it->orig_w == w && it->orig_h == h) return &it->rep;
    }
    return NULL;
}

void texpack_frame(void) {
    frame_no++;
    uploaded_this_frame = 0;
    for (int i = 0; i < n_items && waiting_bytes; i++)   /* read but not drawn for a second: give the memory back */
        if (items[i].state == P_READY && items[i].used + 60 < frame_no) {
            drop_pixels(&items[i]);
            InterlockedExchangeAdd64(&waiting_bytes, -(LONG64)items[i].bytes);
            InterlockedExchange(&items[i].state, P_IDLE);
        }
    size_t limit = (size_t)g_cfg.texture_memory << 20;
    while (n_loaded && (loaded_bytes > limit || n_loaded >= MAX_LOADED)) {
        item *old = NULL;
        for (int i = 0; i < n_items; i++) if (items[i].state == P_LOADED && (!old || items[i].used < old->used)) old = &items[i];
        if (!old || old->used + 2 > frame_no) break;   /* all in use: stay over */
        unload(old); n_evicts++;
    }
}
