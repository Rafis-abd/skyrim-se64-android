#ifndef SE64_REMAP64_H
#define SE64_REMAP64_H
#include <stdint.h>

/* Input callbacks only latch an edge. GFx belongs to the menu poll.
 * -1 idle, 0 waiting, positive key pending. */
static int32_t se64_remap_edge = -1;
static inline void se64_remap_note(int32_t key) {
    int32_t waiting = 0;
    if (key > 0) __atomic_compare_exchange_n(&se64_remap_edge, &waiting, key,
            0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED);
}
static inline void se64_remap_arm(void) {
    __atomic_store_n(&se64_remap_edge, 0, __ATOMIC_RELEASE);
}
static inline int32_t se64_remap_poll(int live, unsigned ticks) {
    int32_t key = __atomic_load_n(&se64_remap_edge, __ATOMIC_ACQUIRE);
    if (key < 0 || (live && !key && ticks < 200)) return 0;
    key = __atomic_exchange_n(&se64_remap_edge, -1, __ATOMIC_ACQ_REL);
    if (!live || key < 0) return 0;
    return (!key || key == 1 || key == 271 || key == 277) ? -1 : key;
}
#endif
