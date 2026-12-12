#ifndef SE64_AIM_LIST64_H
#define SE64_AIM_LIST64_H
#include "se64_skse_storage64.h"
#include <sys/mman.h>
#include <fcntl.h>
#include <time.h>

/* Single writer in each direction. High 22 bits identify an open, low
 * ten bits encode row count or reply. See Se64AimChannel.java. */
enum { AIM_ROWS = 512, AIM_EMPTY = 513, AIM_CANCEL = 513, AIM_READY = 514, AIM_MASK = 1023 };
typedef struct {
    uint32_t request, reply;
    char rows[AIM_ROWS][260];
} Se64AimPage;
typedef struct {
    Se64AimPage *page;
    uint32_t token, count;
    uint64_t started;
    int active, loaded, published, cancelling;
} Se64AimList;

static inline int se64_aim_attach(Se64AimList *list, const char *dir) {
    if (list->page) return 1;
    char name[600];
    if (snprintf(name, sizeof name, "%s/aim-list.shm", dir) >= (int)sizeof name) return 0;
    int fd = open(name, O_RDWR | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0) return 0;
    struct stat sb;
    void *page = MAP_FAILED;
    if (!fstat(fd, &sb) && S_ISREG(sb.st_mode) && sb.st_size == sizeof(Se64AimPage))
        page = mmap(NULL, sizeof(Se64AimPage), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (page == MAP_FAILED) return 0;
    list->page = (Se64AimPage *)page;
    return 1;
}

static inline void se64_aim_detach(Se64AimList *list) {
    if (!list->page) return;
    __atomic_store_n(&list->page->request, 0, __ATOMIC_RELEASE);
    munmap(list->page, sizeof(Se64AimPage));
    list->page = NULL;
}

/* Only the present thread touches the mapping. Papyrus requests an open
 * with a CAS and observes active via UI.IsMenuOpen. */
static inline void se64_aim_open(Se64AimList *list) {
    int idle = 0;
    __atomic_compare_exchange_n(&list->active, &idle, 1, 0, __ATOMIC_RELEASE, __ATOMIC_RELAXED);
}
static inline int se64_aim_active(Se64AimList *list) {
    return __atomic_load_n(&list->active, __ATOMIC_ACQUIRE);
}
static inline void se64_aim_finish(Se64AimList *list) {
    if (list->page) __atomic_store_n(&list->page->request, 0, __ATOMIC_RELEASE);
    list->loaded = list->published = list->cancelling = 0;
    list->started = list->count = 0;
    __atomic_store_n(&list->active, 0, __ATOMIC_RELEASE);
}

static inline int se64_aim_publish(Se64AimList *list, const char *const *rows, uint32_t count) {
    if (!list->loaded || list->published || list->cancelling || count > AIM_ROWS) return 0;
    for (uint32_t i = 0; i < count; ++i) {
        if (!rows[i] || !rows[i][0] || strlen(rows[i]) >= sizeof(list->page->rows[i])) return 0;
        strcpy(list->page->rows[i], rows[i]);
    }
    list->count = count;
    list->published = 1;
    __atomic_store_n(&list->page->request, list->token | (count ? count : AIM_EMPTY), __ATOMIC_RELEASE);
    return 1;
}

/* UIMenuBase waits in script time. Only after OnLoadMenu has published
 * the rows and Android confirms display, keep this present in the modal
 * menu. The Android UI thread owns input independently of guest frames.
 * No script/clock changes. Losing the presenter releases the wait. */
static inline uint32_t se64_aim_modal_reply(Se64AimList *list, uint32_t code) {
    const struct timespec interval = { 0, 10000000 };
    unsigned stale = 0;
    for (unsigned tick = 0; tick < 6000; ++tick) {
        nanosleep(&interval, NULL);
        uint32_t reply = __atomic_load_n(&list->page->reply, __ATOMIC_ACQUIRE);
        if ((reply & ~AIM_MASK) != list->token) return AIM_CANCEL;
        uint32_t next = reply & AIM_MASK;
        if (next <= AIM_CANCEL) return next ? next : AIM_CANCEL;
        if (next != code) stale = 0;
        else if (++stale >= 150) return AIM_CANCEL;
        code = next;
    }
    return AIM_CANCEL;
}

static inline void se64_aim_poll(Se64AimList *list, Se64SkseStorageStore64 *st, uint64_t ns) {
    if (!se64_aim_active(list)) return;
    if (!list->started && !list->cancelling) {
        if (!se64_aim_attach(list, st->run_dir)) list->cancelling = 1;
        else {
            list->started = ns ? ns : 1;
            list->token += AIM_MASK + 1u;
            if (!list->token) list->token = AIM_MASK + 1u;
            __atomic_store_n(&list->page->reply, 0, __ATOMIC_RELEASE);
            __atomic_store_n(&list->page->request, list->token, __ATOMIC_RELEASE);
        }
    }
    uint32_t reply = list->page ? __atomic_load_n(&list->page->reply, __ATOMIC_ACQUIRE) : 0;
    uint32_t code = (reply & ~AIM_MASK) == list->token ? reply & AIM_MASK : 0;
    if (list->published && !list->cancelling && code > AIM_READY)
        code = se64_aim_modal_reply(list, code);
    if (code == AIM_CANCEL || (!list->published && ns > list->started &&
        ns - list->started > UINT64_C(10000000000))) list->cancelling = 1;
    int rc = 0;
    if (list->cancelling) {
        rc = se64_skse_list_event64(st, -1, NULL);
    } else if (!list->loaded && code == AIM_READY) {
        rc = se64_skse_list_event64(st, -2, NULL);
        if (rc > 0) { list->loaded = 1; return; }
    } else if (list->published && code && code <= list->count) {
        char selected[260];
        memcpy(selected, list->page->rows[code - 1], sizeof selected);
        selected[sizeof selected - 1] = 0;
        rc = se64_skse_list_event64(st, (int)code - 1, selected);
    }
    /* Zero means temporarily full. Retry without partially dispatching. */
    if (rc) se64_aim_finish(list);
}
#endif
