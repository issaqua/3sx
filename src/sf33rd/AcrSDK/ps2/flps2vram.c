#include "sf33rd/AcrSDK/ps2/flps2vram.h"
#include "common.h"
#include "sf33rd/AcrSDK/common/memfound.h"
#include "sf33rd/AcrSDK/common/plcommon.h"
#include "sf33rd/AcrSDK/common/prilay.h"
#include "sf33rd/AcrSDK/ps2/flps2etc.h"
#include "sf33rd/AcrSDK/ps2/foundaps2.h"

#include "core/renderer.h"

#include <SDL3/SDL.h>

#include <libgraph.h>

#include <assert.h>
#include <memory.h>

#define ERR_STOP                                                                                                       \
    while (1) {}

static s32 flPS2ConvertTextureFromContext(plContext* lpcontext, FLTexture* lpflTexture, u32 type);
u32 flPS2GetTextureSize(u32 format, s32 dw, s32 dh, s32 bnum);
static s32 flPS2LockTexture(FLTexture* lpflTexture, plContext* lpcontext, u32 flag);
s32 flPS2UnlockTexture(FLTexture*);

/* ===================== Lane C: shallow helpers (behaviour-preserving) =====================
 * Decomposed from the large VRAM routines below. Public API and data tables unchanged.
 * The pixelformat helpers reproduce the exact field values the original switches set. */

/* ---- flPS2ConvertContext pixel decomposition ---- */

typedef struct {
    u32 r;
    u32 g;
    u32 b;
    u32 a;
} flRGBA;

typedef struct {
    u32 type;
    u32 direction;
    u32 wk0;
    u32 wk1;
    s32 y;
    s32 x;
} flCvtState;

static u32 flPS2ReadPixel(const u8* src, s32 bitdepth) {
    switch (bitdepth) {
    case 2:
        return ((u16*)src)[0];
    case 3:
        return (src[2] << 16) | (src[1] << 8) | src[0];
    default:
        return ((u32*)src)[0]; /* bitdepth 4 */
    }
}

static void flPS2WritePixel(u8* dst, s32 bitdepth, u32 color, const flRGBA* c) {
    switch (bitdepth) {
    case 2:
        ((u16*)dst)[0] = color;
        break;
    case 3:
        dst[0] = c->r;
        dst[1] = c->g;
        dst[2] = c->b;
        break;
    default:
        ((u32*)dst)[0] = color;
        break; /* bitdepth 4 */
    }
}

static u32 flPS2Alpha32ToDst(u32 a, u32 direction) {
    if (direction != 0) {
        return (a == 0x80) ? 0xFF : a * 2;
    }

    if (a == 0xFF) {
        return 0x80;
    }

    if (a == 0) {
        return 0;
    }

    return (a >> 1) == 0 ? 1 : (a >> 1);
}

static void flPS2SplitChannels(const plContext* s, u32 color, flRGBA* out) {
    out->r = (s->pixelformat.rm & (color >> s->pixelformat.rs)) << (8 - s->pixelformat.rl);
    out->g = (s->pixelformat.gm & (color >> s->pixelformat.gs)) << (8 - s->pixelformat.gl);
    out->b = (s->pixelformat.bm & (color >> s->pixelformat.bs)) << (8 - s->pixelformat.bl);
    out->a = (s->pixelformat.am & (color >> s->pixelformat.as)) << (8 - s->pixelformat.al);
}

static u32 flPS2MergeChannels(const plContext* d, const flRGBA* c) {
    return ((d->pixelformat.am & (c->a >> (8 - d->pixelformat.al))) << d->pixelformat.as) |
           (((d->pixelformat.bm & (c->b >> (8 - d->pixelformat.bl))) << d->pixelformat.bs) |
            (((d->pixelformat.rm & (c->r >> (8 - d->pixelformat.rl))) << d->pixelformat.rs) |
             ((d->pixelformat.gm & (c->g >> (8 - d->pixelformat.gl))) << d->pixelformat.gs)));
}

static u8* flPS2SrcLinePtr(u8* keep_src, s32 bitdepth, flCvtState* st) {
    if ((st->type == 1) && (st->direction == 1)) {
        return keep_src + bitdepth * st->wk0;
    }

    u8* p = keep_src + st->wk1;
    st->wk1 += bitdepth;
    return p;
}

static u8* flPS2DstLinePtr(u8* keep_dst, const plContext* d, flCvtState* st) {
    if ((st->type == 1) && (st->direction == 0)) {
        return keep_dst + d->bitdepth * st->wk0;
    }

    return keep_dst + (d->pitch * st->y) + (d->bitdepth * st->x);
}

/* ---- flPS2GetTextureInfoFromContext decomposition ---- */

static s32 flPS2CheckMipChain(plContext* bits, s32 bnum) {
    if (bnum <= 1) {
        return 1;
    }

    if (bnum > 7) {
        flLogOut("Not supported mipmap texture @flPS2GetTextureInfoFromContext");
        assert(0);
        return 0;
    }

    s32 ok = 1;
    plContext* lpcon = bits + 1;
    s32 dw = bits->width;
    s32 dh = bits->height;

    for (s32 lp0 = 1; lp0 < bnum; lp0++) {
        dw >>= 1;
        dh >>= 1;
        ok = ok && ((lpcon->width == dw) && (lpcon->height == dh));
        lpcon += 1;
    }

    if (!ok) {
        flLogOut("Not supported mipmap texture @flPS2GetTextureInfoFromContext");
        assert(0);
        return 0;
    }

    return 1;
}

static s32 flPS2TextureFormat(s32 bitdepth, u32* format, u32* out_bd) {
    switch (bitdepth) {
    case 0:
        *format = SCE_GS_PSMT4;
        *out_bd = 0;
        break;
    case 1:
        *format = SCE_GS_PSMT8;
        *out_bd = 1;
        break;
    case 2:
        *format = SCE_GS_PSMCT16;
        *out_bd = 2;
        break;
    case 3:
        *format = SCE_GS_PSMCT24;
        *out_bd = 3;
        break;
    case 4:
        *format = SCE_GS_PSMCT32;
        *out_bd = 4;
        break;
    default:
        flLogOut("Not supported texture bit depth @flPS2GetTextureInfoFromContext");
        assert(0);
        return 0;
    }

    return 1;
}

u32 flCreateTextureHandle(plContext* bits, u32 flag) {
    FLTexture* lpflTexture;
    u32 th = flPS2GetTextureHandle();

    if (th == 0) {
        return 0;
    }

    lpflTexture = &flTexture[LO_16_BITS(th) - 1];
    flPS2GetTextureInfoFromContext(bits, 1, th, flag);

    if (bits->ptr == NULL) {
        lpflTexture->mem_handle = flPS2GetSystemMemoryHandle(lpflTexture->size, 2);
    } else {
        flPS2ConvertTextureFromContext(bits, lpflTexture, 0);
        flPS2CreateTextureHandle(th, flag);
    }

    return th;
}

s32 flPS2GetTextureInfoFromContext(plContext* bits, s32 bnum, u32 th, u32 flag) {
    FLTexture* lpflTexture = &flTexture[LO_16_BITS(th) - 1];

    if (!flPS2CheckMipChain(bits, bnum)) {
        return 0;
    }

    lpflTexture->be_flag = 1;
    lpflTexture->flag = flag;
    lpflTexture->desc = bits->desc;
    lpflTexture->width = bits->width;
    lpflTexture->height = bits->height;
    lpflTexture->mem_handle = 0;
    lpflTexture->lock_ptr = 0;
    lpflTexture->lock_flag = 0;
    lpflTexture->tex_num = bnum;

    if (!flPS2TextureFormat(bits->bitdepth, &lpflTexture->format, &lpflTexture->bitdepth)) {
        return 0;
    }

    lpflTexture->size =
        flPS2GetTextureSize(lpflTexture->format, lpflTexture->width, lpflTexture->height, lpflTexture->tex_num);
    return 1;
}

s32 flPS2CreateTextureHandle(u32 th, u32 flag) {
    Renderer_CreateTexture(th);
    return 1;
}

/* ---- slot pool helpers (behaviour-preserving; texture/palette pairs deduped) ---- */

static s32 flPS2ScanFreeSlot(const FLTexture* arr, s32 max) {
    s32 i;

    for (i = 0; i < max; i++) {
        if (!arr[i].be_flag) {
            break;
        }
    }

    return i;
}

static u32 flPS2AllocSlot(const FLTexture* arr, s32 max, const char* err) {
    s32 i = flPS2ScanFreeSlot(arr, max);

    if (i == max) {
        fatal_error(err);
    }

    return (u32)i + 1;
}

u32 flPS2GetTextureHandle() {
    return flPS2AllocSlot(flTexture, FL_TEXTURE_MAX, "ERROR flPS2GetTextureHandle flps2vram.c");
}

u32 flCreatePaletteHandle(plContext* lpcontext, u32 flag) {
    FLTexture* lpflPalette;
    u32 ph = flPS2GetPaletteHandle();

    if (ph == 0) {
        return 0;
    }

    lpflPalette = &flPalette[HI_16_BITS(ph) - 1];
    flPS2GetPaletteInfoFromContext(lpcontext, ph, flag);

    if (lpcontext->ptr == NULL) {
        lpflPalette->mem_handle = flPS2GetSystemMemoryHandle(lpflPalette->size, 2);
    } else {
        if (lpcontext->width == 256) {
            flPS2ConvertTextureFromContext(lpcontext, lpflPalette, 1);
        } else {
            flPS2ConvertTextureFromContext(lpcontext, lpflPalette, 0);
        }

        flPS2CreatePaletteHandle(ph, flag);
    }

    return ph >> 16;
}

s32 flPS2GetPaletteInfoFromContext(plContext* bits, u32 ph, u32 flag) {
    FLTexture* lpflPalette = &flPalette[((ph & 0xFFFF0000) >> 0x10) - 1];

    if (bits->height != 1) {
        flLogOut("Supported only 1 palette. Unallocatable. @flCreatePaletteHandle");
        return 0;
    }

    switch (bits->bitdepth) {
    default:
        flLogOut("Not supported texture bit depth @flCreatePaletteHandle");
        return 0;

    case 2:
        lpflPalette->format = 2;
        lpflPalette->bitdepth = 2;
        break;

    case 3:
        lpflPalette->format = 1;
        lpflPalette->bitdepth = 3;
        break;

    case 4:
        lpflPalette->format = 0;
        lpflPalette->bitdepth = 4;
        break;
    }

    if (bits->width == 256) {
        lpflPalette->width = 16;
        lpflPalette->height = 16;
    } else {
        lpflPalette->width = 8;
        lpflPalette->height = 2;
    }

    lpflPalette->desc = bits->desc;
    lpflPalette->flag = flag;
    lpflPalette->be_flag = 1;
    lpflPalette->mem_handle = 0;
    lpflPalette->lock_ptr = 0;
    lpflPalette->lock_flag = 0;
    lpflPalette->tex_num = 1;
    lpflPalette->size =
        flPS2GetTextureSize(lpflPalette->format, lpflPalette->width, lpflPalette->height, lpflPalette->tex_num);
    return 1;
}

s32 flPS2CreatePaletteHandle(u32 ph, u32 flag) {
    Renderer_CreatePalette(ph);
    return 1;
}

u32 flPS2GetPaletteHandle() {
    return flPS2AllocSlot(flPalette, FL_PALETTE_MAX, "ERROR flPS2GetPaletteHandle flps2vram.c") << 16;
}

static s32 flPS2ReleaseSlot(FLTexture* arr, s32 max, u32 handle,
                            void (*destroy)(unsigned int), const char* err) {
    if (handle == 0) {
        fatal_error(err);
    }

    if (handle > (u32)max) {
        fatal_error(err);
    }

    FLTexture* slot = &arr[handle - 1];

    if (slot->be_flag == 0) {
        fatal_error(err);
    }

    destroy(handle);

    if (slot->mem_handle != 0) {
        flPS2ReleaseSystemMemory(slot->mem_handle);
    }

    SDL_zerop(slot);
    return 1;
}

s32 flReleaseTextureHandle(u32 texture_handle) {
    return flPS2ReleaseSlot(flTexture, FL_TEXTURE_MAX, texture_handle,
                            Renderer_DestroyTexture, "ERROR flReleaseTextureHandle flps2vram.c");
}

s32 flReleasePaletteHandle(u32 palette_handle) {
    return flPS2ReleaseSlot(flPalette, FL_PALETTE_MAX, palette_handle,
                            Renderer_DestroyPalette, "ERROR flReleasePaletteHandle flps2vram.c");
}

s32 flLockTexture(Rect* lprect, u32 th, plContext* lpcontext, u32 flag) {
    FLTexture* lpflTexture = &flTexture[th - 1];

    if (th > FL_TEXTURE_MAX) {
        return 0;
    }

    if (!lpflTexture->be_flag) {
        return 0;
    }

    return flPS2LockTexture(lpflTexture, lpcontext, flag);
}

s32 flLockPalette(Rect* lprect, u32 th, plContext* lpcontext, u32 flag) {
    FLTexture* lpflPalette = &flPalette[th - 1];

    if (th > FL_PALETTE_MAX) {
        return 0;
    }

    if (!lpflPalette->be_flag) {
        return 0;
    }

    if (flPS2LockTexture(lpflPalette, lpcontext, flag) == 0) {
        return 0;
    }

    if ((lpflPalette->width == 16) && (lpflPalette->height == 16)) {
        lpcontext->width = 256;
        lpcontext->height = 1;
    } else {
        lpcontext->width = 16;
        lpcontext->height = 1;
    }

    lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
    return 1;
}

/* ---- flPS2LockTexture pixelformat presets (behaviour-preserving) ----
 * One table-driven applier replaces the three near-identical Base/Swap pairs.
 * Preset index: 0 = 16bpp (PSMCT16), 1 = 24bpp (PSMCT24), 2 = 32bpp (PSMCT32).
 * Swap variant exchanges the red/blue shifts (rs = 0, bs = the preset's old rs). */

typedef struct {
    s32 rl;
    s32 rs;
    s32 rm;
    s32 gl;
    s32 gs;
    s32 gm;
    s32 bl;
    s32 bs;
    s32 bm;
    s32 al;
    s32 as;
    s32 am;
} flPfPreset;

static const flPfPreset flPS2PfPresets[3] = {
    { 5, 0xA, 0x1F, 5, 5, 0x1F, 5, 0, 0x1F, 1, 0xF, 1 },
    { 8, 0x10, 0xFF, 8, 8, 0xFF, 8, 0, 0xFF, 0, 0, 0 },
    { 8, 0x10, 0xFF, 8, 8, 0xFF, 8, 0, 0xFF, 8, 0x18, 0xFF },
};

static void flPS2ApplyPfPreset(plContext* c, s32 preset) {
    const flPfPreset* p = &flPS2PfPresets[preset];
    c->pixelformat.rl = p->rl;
    c->pixelformat.rs = p->rs;
    c->pixelformat.rm = p->rm;
    c->pixelformat.gl = p->gl;
    c->pixelformat.gs = p->gs;
    c->pixelformat.gm = p->gm;
    c->pixelformat.bl = p->bl;
    c->pixelformat.bs = p->bs;
    c->pixelformat.bm = p->bm;
    c->pixelformat.al = p->al;
    c->pixelformat.as = p->as;
    c->pixelformat.am = p->am;
}

static void flPS2ApplyPfSwap(plContext* c, s32 preset, s32 blue_shift) {
    flPS2ApplyPfPreset(c, preset);
    c->pixelformat.rs = 0;
    c->pixelformat.bs = blue_shift;
}

/* ---- flPS2LockTexture format dispatch ---- */

static void flPS2LockFormatPlain(plContext* lpcontext, s32 format) {
    switch (format) {
    case 20:
        lpcontext->bitdepth = 0;
        lpcontext->pitch = lpcontext->width / 2;
        break;
    case 19:
        lpcontext->bitdepth = 1;
        lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
        break;
    case 2:
        lpcontext->bitdepth = 2;
        flPS2ApplyPfSwap(lpcontext, 0, 0xA);
        lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
        break;
    case 1:
        lpcontext->bitdepth = 3;
        flPS2ApplyPfSwap(lpcontext, 1, 0x10);
        lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
        break;
    case 0:
        lpcontext->bitdepth = 4;
        flPS2ApplyPfSwap(lpcontext, 2, 0x10);
        lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
        break;
    }
}

static void flPS2LockFormatConvert(plContext* lpcontext, plContext* src, FLTexture* lpflTexture, s32 format) {
    switch (format) {
    case 20:
        lpcontext->bitdepth = 0;
        lpcontext->pitch = lpcontext->width / 2;
        flMemcpy(lpcontext->ptr, src->ptr, lpflTexture->size);
        break;
    case 19:
        lpcontext->bitdepth = 1;
        lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
        flMemcpy(lpcontext->ptr, src->ptr, lpflTexture->size);
        break;
    case 2:
        lpcontext->bitdepth = 2;
        flPS2ApplyPfPreset(lpcontext, 0);
        lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
        src->bitdepth = 2;
        flPS2ApplyPfSwap(src, 0, 0xA);
        src->pitch = src->width * src->bitdepth;
        plConvertContext(lpcontext, src);
        break;
    case 1:
        lpcontext->bitdepth = 3;
        flPS2ApplyPfPreset(lpcontext, 1);
        lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
        src->bitdepth = 3;
        flPS2ApplyPfSwap(src, 1, 0x10);
        src->pitch = src->width * src->bitdepth;
        plConvertContext(lpcontext, src);
        break;
    case 0:
        lpcontext->bitdepth = 4;
        flPS2ApplyPfPreset(lpcontext, 2);
        lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
        src->bitdepth = 4;
        flPS2ApplyPfSwap(src, 2, 0x10);
        src->pitch = src->width * src->bitdepth;
        plConvertContext(lpcontext, src);
        break;
    }
}

/* ---- flPS2LockTexture flag cases ---- */

static void flPS2LockCase0(FLTexture* lpflTexture, plContext* lpcontext) {
    u8* buff_ptr;
    u8* buff_ptr1;
    plContext src;

    if (lpflTexture->mem_handle == 0) {
        buff_ptr1 = mflTemporaryUse(lpflTexture->size * 2);
        buff_ptr = buff_ptr1 + lpflTexture->size;
        // Loading an image from VRAM used to be here
    } else {
        buff_ptr = mflTemporaryUse(lpflTexture->size);
        buff_ptr1 = flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
    }

    lpflTexture->lock_ptr = (uintptr_t)buff_ptr;
    lpcontext->ptr = buff_ptr;
    src.desc = lpcontext->desc;
    src.width = lpcontext->width;
    src.height = lpcontext->height;
    src.ptr = buff_ptr1;

    flPS2LockFormatConvert(lpcontext, &src, lpflTexture, lpflTexture->format);
}

static void flPS2LockCase1(FLTexture* lpflTexture, plContext* lpcontext) {
    u8* buff_ptr;
    u8* buff_ptr1;

    buff_ptr = mflTemporaryUse(lpflTexture->size);

    if (lpflTexture->mem_handle == 0) {
        // Loading an image from VRAM used to be here
    } else {
        buff_ptr1 = flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
        flMemcpy(buff_ptr, buff_ptr1, lpflTexture->size);
    }

    lpflTexture->lock_ptr = (uintptr_t)buff_ptr;
    lpcontext->ptr = buff_ptr;

    flPS2LockFormatPlain(lpcontext, lpflTexture->format);
}

static void flPS2LockCase23(FLTexture* lpflTexture, plContext* lpcontext) {
    u8* buff_ptr;

    if (lpflTexture->mem_handle == 0) {
        buff_ptr = mflTemporaryUse(lpflTexture->size);
    } else {
        buff_ptr = flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
    }

    lpflTexture->lock_ptr = (uintptr_t)buff_ptr;
    lpcontext->ptr = buff_ptr;

    flPS2LockFormatPlain(lpcontext, lpflTexture->format);
}

static s32 flPS2LockTexture(FLTexture* lpflTexture, plContext* lpcontext, u32 flag) {
    lpflTexture->lock_flag = flag;
    lpcontext->desc = lpflTexture->desc;
    lpcontext->width = lpflTexture->width;
    lpcontext->height = lpflTexture->height;

    switch (flag & 3) {
    case 0:
        flPS2LockCase0(lpflTexture, lpcontext);
        break;
    case 1:
        flPS2LockCase1(lpflTexture, lpcontext);
        break;
    case 2:
    case 3:
        flPS2LockCase23(lpflTexture, lpcontext);
        break;
    }

    lpcontext->desc = lpcontext->desc | 2;
    return 1;
}

static s32 flPS2UnlockSlot(FLTexture* arr, s32 max, u32 th, void (*unlock)(unsigned int)) {
    if (th > (u32)max) {
        return 0;
    }

    if (!arr[th - 1].be_flag) {
        return 0;
    }

    const s32 ret = flPS2UnlockTexture(&arr[th - 1]);
    unlock(th);
    return ret;
}

s32 flUnlockTexture(u32 th) {
    return flPS2UnlockSlot(flTexture, FL_TEXTURE_MAX, th, Renderer_UnlockTexture);
}

s32 flUnlockPalette(u32 th) {
    return flPS2UnlockSlot(flPalette, FL_PALETTE_MAX, th, Renderer_UnlockPalette);
}

/* ---- flPS2UnlockTexture decomposition (behaviour-preserving) ----
 * The lock_flag cases split into shallow helpers; the format-2/1/0 convert
 * branches reuse the pixelformat presets instead of inlining the fields. */

static void flPS2UnlockConvertFormat(plContext* src, plContext* dst, u32 format) {
    switch (format) {
    case SCE_GS_PSMCT16:
        src->bitdepth = 2;
        flPS2ApplyPfPreset(src, 0);
        src->pitch = src->width * src->bitdepth;
        dst->bitdepth = 2;
        flPS2ApplyPfSwap(dst, 0, 0xA);
        dst->pitch = dst->width * dst->bitdepth;
        plConvertContext(dst, src);
        break;
    case SCE_GS_PSMCT24:
        src->bitdepth = 3;
        flPS2ApplyPfPreset(src, 1);
        src->pitch = src->width * src->bitdepth;
        dst->bitdepth = 3;
        flPS2ApplyPfSwap(dst, 1, 0x10);
        dst->pitch = dst->width * dst->bitdepth;
        plConvertContext(dst, src);
        break;
    case SCE_GS_PSMCT32:
        src->bitdepth = 4;
        flPS2ApplyPfPreset(src, 2);
        src->pitch = src->width * src->bitdepth;
        dst->bitdepth = 4;
        flPS2ApplyPfSwap(dst, 2, 0x10);
        dst->pitch = dst->width * dst->bitdepth;
        plConvertContext(dst, src);
        break;
    default:
        break;
    }
}

static void flPS2UnlockSlot0(FLTexture* lpflTexture) {
    u8* buff_ptr;
    u8* buff_ptr1;
    plContext src;
    plContext dst;

    if (lpflTexture->mem_handle != 0) {
        buff_ptr = flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
    } else {
        buff_ptr = mflTemporaryUse(lpflTexture->size);
    }
    buff_ptr1 = (u8*)lpflTexture->lock_ptr;

    src.desc = lpflTexture->desc;
    src.width = lpflTexture->width;
    src.height = lpflTexture->height;
    src.ptr = buff_ptr1;
    dst.desc = lpflTexture->desc;
    dst.width = lpflTexture->width;
    dst.height = lpflTexture->height;
    dst.ptr = buff_ptr;

    switch (lpflTexture->format) {
    case SCE_GS_PSMT4:
    case SCE_GS_PSMT8:
        flMemcpy(buff_ptr, buff_ptr1, lpflTexture->size);
        break;
    case SCE_GS_PSMCT16:
    case SCE_GS_PSMCT24:
    case SCE_GS_PSMCT32:
        flPS2UnlockConvertFormat(&src, &dst, lpflTexture->format);
        break;
    default:
        break;
    }
}

static void flPS2UnlockSlot1(FLTexture* lpflTexture) {
    if (lpflTexture->mem_handle == 0) {
        return;
    }

    u8* buff_ptr = flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
    u8* buff_ptr1 = (u8*)lpflTexture->lock_ptr;
    flMemcpy(buff_ptr, buff_ptr1, lpflTexture->size);
}

s32 flPS2UnlockTexture(FLTexture* lpflTexture) {
    switch (lpflTexture->lock_flag & 3) {
    case 0:
        flPS2UnlockSlot0(lpflTexture);
        break;
    case 1:
        flPS2UnlockSlot1(lpflTexture);
        break;
    case 2:
    case 3:
        break;
    default:
        break;
    }

    lpflTexture->desc &= ~2;
    return 1;
}

u32 flPS2GetTextureSize(u32 format, s32 dw, s32 dh, s32 bnum) {
    u32 tex_size;
    s32 lp0;

    tex_size = 0;

    for (lp0 = 0; lp0 < bnum; lp0++) {
        switch (format) {
        case 0:
        case 1:
            tex_size += dw * dh * 4;
            break;

        case 2:
        case 10:
            tex_size += dw * dh * 2;
            break;

        case 19:
            tex_size += dw * dh;
            break;

        case 20:
            tex_size += (dw * dh) >> 1;
            break;
        }

        dw >>= 1;
        dh >>= 1;
    }

    return tex_size;
}

/* Per-mip-level conversion: returns the byte advance for the level.
 * The PSMCT branches reuse the pixelformat presets (base + red/blue swap),
 * reproducing the exact field values the inline blocks used to set. */
typedef struct {
    u8* dst_ptr;
    u32 type;
    s32 lp0;
} flCvtLevel;

static s32 flPS2ConvertLevel(plContext* lpcontext, plContext* tcon, const FLTexture* tex,
                             const flCvtLevel* lv) {
    s32 dw = tex->width >> lv->lp0;
    s32 dh = tex->height >> lv->lp0;

    switch (tex->format) {
    default:
        flLogOut("Not supported texture bit depth @flPS2ConvertTextureFromContext");
        return 0;
    case SCE_GS_PSMT4:
        flMemcpy(lv->dst_ptr, lpcontext->ptr, tex->size);
        return (dw * dh) >> 1;
    case SCE_GS_PSMT8:
        flMemcpy(lv->dst_ptr, lpcontext->ptr, tex->size);
        return dw * dh;
    case SCE_GS_PSMCT16:
        tcon->ptr = lv->dst_ptr;
        flPS2ApplyPfSwap(tcon, 0, 0xA);
        flPS2ConvertContext(lpcontext, tcon, 0, lv->type);
        return dw * dh * 2;
    case SCE_GS_PSMCT24:
        tcon->ptr = lv->dst_ptr;
        flPS2ApplyPfSwap(tcon, 1, 0x10);
        flPS2ConvertContext(lpcontext, tcon, 0, lv->type);
        return dw * dh * 4;
    case SCE_GS_PSMCT32:
        tcon->ptr = lv->dst_ptr;
        flPS2ApplyPfSwap(tcon, 2, 0x10);
        flPS2ConvertContext(lpcontext, tcon, 0, lv->type);
        return dw * dh * 4;
    }
}

s32 flPS2ConvertTextureFromContext(plContext* lpcontext, FLTexture* lpflTexture, u32 type) {
    plContext tcon;
    flCvtLevel lv;

    lpflTexture->mem_handle = flPS2GetSystemMemoryHandle(lpflTexture->size, 2);
    lv.dst_ptr = flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
    lv.type = type;
    tcon.bitdepth = lpcontext->bitdepth;
    tcon.desc = lpcontext->desc;

    for (s32 lp0 = 0; lp0 < lpflTexture->tex_num; lp0++) {
        s32 dw = lpflTexture->width >> lp0;
        s32 dh = lpflTexture->height >> lp0;

        lv.lp0 = lp0;
        tcon.width = dw;
        tcon.height = dh;
        tcon.pitch = tcon.width * tcon.bitdepth;
        lv.dst_ptr += flPS2ConvertLevel(lpcontext, &tcon, lpflTexture, &lv);
        lpcontext++;
    }

    return 1;
}

s32 flPS2ConvertContext(plContext* lpSrc, plContext* lpDst, u32 direction, u32 type) {
    s32 x;
    s32 y;
    u32 color;
    flRGBA px;
    flCvtState st;
    u8* keep_src;
    u8* keep_dst;
    u8* src;
    u8* dst;

    keep_src = lpSrc->ptr;
    keep_dst = lpDst->ptr;
    st.type = type;
    st.direction = direction;
    st.wk0 = 0;
    st.wk1 = 0;

    for (y = 0; y < lpDst->height; y++) {
        st.y = y;
        for (x = 0; x < lpDst->width; x++) {
            st.x = x;
            src = flPS2SrcLinePtr(keep_src, lpSrc->bitdepth, &st);
            color = flPS2ReadPixel(src, lpSrc->bitdepth);
            flPS2SplitChannels(lpSrc, color, &px);
            dst = flPS2DstLinePtr(keep_dst, lpDst, &st);

            if (lpSrc->bitdepth == 4) {
                px.a = flPS2Alpha32ToDst(px.a, direction);
            }

            color = flPS2MergeChannels(lpDst, &px);
            flPS2WritePixel(dst, lpSrc->bitdepth, color, &px);
            st.wk0 += 1;
        }
    }

    return 1;
}
