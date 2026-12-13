#ifndef SE64_SKSE_KEY_EDGES64_H
#define SE64_SKSE_KEY_EDGES64_H
#include <stdint.h>
#include "se64_remap64.h"

/* Process-wide last gamepad/keyboard SKSE keycode edges (no _Thread_local: Gate G2 compliant). */
static int32_t  se64_skse_last_down_kc64 = 0;
static int32_t  se64_skse_last_up_kc64   = 0;
static uint32_t se64_skse_last_xpad_bits64 = 0u;

static inline int32_t se64_skse_xpad_bit_to_kc64(uint32_t mask) {
    /* Bits 0..15: XINPUT wButtons; 16=LT, 17=RT.
     * Prioritize BACK (0x0020=271) & START (0x0010=270) ahead of stick/dpad so
     * SkyUI ContainerMenu/InventoryMenu switchTab (271) is never masked. */
    static const struct { uint32_t bit; int32_t kc; } kMap[16] = {
        { 0x0020u, 271 }, { 0x0010u, 270 },                                      /* BACK START */
        { 0x1000u, 276 }, { 0x2000u, 277 }, { 0x4000u, 278 }, { 0x8000u, 279 }, /* A B X Y */
        { 0x0100u, 274 }, { 0x0200u, 275 }, { 0x0040u, 272 }, { 0x0080u, 273 }, /* LB RB L3 R3 */
        { 0x0001u, 266 }, { 0x0002u, 267 }, { 0x0004u, 268 }, { 0x0008u, 269 }, /* DPAD U D L R */
        { (1u << 16), 280 }, { (1u << 17), 281 }                                 /* LT RT */
    };
    for (unsigned i = 0u; i < 16u; ++i) {
        if (mask & kMap[i].bit) return kMap[i].kc;
    }
    return -1;
}

static inline void se64_skse_note_xinput_bytes64(const uint8_t out[16]) {
    if (!out) return;
    /* Track digital XInput buttons + analog triggers only (never analog stick noise,
     * which otherwise overwrites last_down_kc64 with 266..269 when releasing a stick
     * before pressing Select/Back 271 in SkyUI containers). */
    uint32_t bits = (uint32_t)out[4] | ((uint32_t)out[5] << 8);
    if (out[6] >= 30u) bits |= (1u << 16);
    if (out[7] >= 30u) bits |= (1u << 17);
    uint32_t prev = __atomic_exchange_n(&se64_skse_last_xpad_bits64, bits, __ATOMIC_ACQ_REL);
    uint32_t pressed  = bits & ~prev;
    uint32_t released = prev & ~bits;
    if (pressed) {
        int32_t kc = se64_skse_xpad_bit_to_kc64(pressed);
        se64_remap_note(kc);
        if (kc > 0) __atomic_store_n(&se64_skse_last_down_kc64, kc, __ATOMIC_RELEASE);
    }
    if (released) {
        int32_t kc = se64_skse_xpad_bit_to_kc64(released);
        if (kc > 0) __atomic_store_n(&se64_skse_last_up_kc64, kc, __ATOMIC_RELEASE);
    }
}

/* The input owner has already converted the SDL scancode to DirectInput. */
static inline void se64_skse_note_keyboard64(uint32_t dik, int down) {
    if (down && dik < 256u) se64_remap_note(dik);
    if (dik && dik < 256u)
        __atomic_store_n(down ? &se64_skse_last_down_kc64 : &se64_skse_last_up_kc64,
                         (int32_t)dik, __ATOMIC_RELEASE);
}
#endif
