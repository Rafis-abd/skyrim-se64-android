/* Host partner for AimChannelCheck.java. Input is the deployed plugin manifest,
 * not a running TESDataHandler. No guest execution is assumed. */
#include "../engine/skse/se64_aim_list64.h"
#include <assert.h>
#include <time.h>

static Se64SkseStorageStore64 st;
static Se64AimList list;

static void listen_event(const char *key, const char *cb) {
    se64_skse_listener_add64(&st, SE64_SKSE_LISTEN_MODEV, 42, 0, "", key, cb, 0);
}

static void event(const char *name, const char *value, float number) {
    Se64SksePendingEvent64 ev;
    assert(se64_skse_queue_pop64(&st, &ev));
    assert(!strcmp(ev.event_name, name) && ev.vm_handle == 42);
    assert(!strcmp(ev.args[1].s_val, value) && ev.args[2].f_val == number);
    fprintf(stderr, "%s [%s] %g\n", name, value, number);
    se64_skse_args_clear64(ev.args, ev.arg_count);
}

static void poll_once(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    se64_aim_poll(&list, &st, (uint64_t)t.tv_sec * 1000000000u + t.tv_nsec);
    nanosleep(&(struct timespec){0, 10000000}, NULL);
}

int main(void) {
    alarm(60);
    assert(!pthread_mutex_init(&st.mu, NULL));
    st.initialized = 1;
    strcpy(st.run_dir, ".");
    listen_event("UIListMenu_LoadMenu", "OnLoadMenu");
    listen_event("UIListMenu_CloseMenu", "OnUnloadMenu");
    listen_event("UIListMenu_SelectItemText", "OnSelectText");
    listen_event("UIListMenu_SelectItem", "OnSelect");
    FILE *fp = fopen("se64.plugins", "r");
    assert(fp);
    const char *rows[AIM_ROWS];
    char line[300];
    unsigned n = 0;
    while (fgets(line, sizeof line, fp)) {
        if (line[0] != '*') continue;
        line[strcspn(line, "\r\n")] = 0;
        assert(n < AIM_ROWS);
        rows[n++] = strdup(line + 1);
    }
    fclose(fp);
    assert(n > 1);
    for (int round = 0; round < 2; ++round) {
        se64_aim_open(&list);
        while (!list.loaded && se64_aim_active(&list)) poll_once();
        event("OnLoadMenu", "", 0);
        assert(se64_aim_publish(&list, rows, n));
        while (se64_aim_active(&list)) poll_once();
        if (!round) {
            event("OnSelectText", rows[1], 0);
            event("OnSelect", "1", 1);
        } else event("OnSelect", "-1", -1);
        event("OnUnloadMenu", "", 0);
        assert(!st.queue_count);
    }
    se64_aim_open(&list);
    se64_aim_poll(&list, &st, 1);
    se64_aim_poll(&list, &st, UINT64_C(11000000000));
    event("OnSelect", "-1", -1);
    event("OnUnloadMenu", "", 0);
    assert(!se64_aim_active(&list));
    /* Lost presenter after display. No more pulses or input. */
    se64_aim_open(&list);
    poll_once();
    list.page->reply = list.token | AIM_READY;
    poll_once();
    event("OnLoadMenu", "", 0);
    assert(se64_aim_publish(&list, rows, n));
    list.page->reply = list.token | (AIM_READY + 1);
    poll_once();
    assert(!se64_aim_active(&list));
    event("OnSelect", "-1", -1);
    event("OnUnloadMenu", "", 0);
    se64_aim_detach(&list);
    pthread_mutex_destroy(&st.mu);
    for (unsigned i = 0; i < n; ++i) free((void *)rows[i]);
}
