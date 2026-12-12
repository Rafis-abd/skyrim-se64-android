/* Host only: cc -std=gnu11 -pthread tests/aim_menu_events.c -lm && ./a.out
 * Replay the UIExtensions 1.2 event contract at the GFx -> Papyrus queue
 * boundary. This does not execute ActionScript or a guest VM. */
#include "../engine/skse/se64_skse_storage64.h"
#include <assert.h>

static Se64SkseStorageStore64 st;

static void listen(uint64_t handle, const char *name, const char *callback) {
    se64_skse_listener_add64(&st, SE64_SKSE_LISTEN_MODEV, handle, 0, "", name, callback, 0);
}

static void expect(const char *cb, const char *name, const char *str, float value) {
    Se64SksePendingEvent64 e;
    assert(se64_skse_queue_pop64(&st, &e));
    assert(e.vm_handle == 42 && !e.is_form_target && !strcmp(e.event_name, cb));
    assert(e.arg_count == 4 && e.args[0].type == 3 && !strcmp(e.args[0].s_val, name));
    assert(e.args[1].type == 3 && !strcmp(e.args[1].s_val, str));
    assert(e.args[2].type == 2 && e.args[2].f_val == value);
    assert(e.args[3].type == 4 && !e.args[3].form_val);
    se64_skse_args_clear64(e.args, e.arg_count);
}

int main(void) {
    assert(!pthread_mutex_init(&st.mu, NULL));
    st.initialized = 1;
    listen(42, "UIListMenu_LoadMenu", "OnLoadMenu");
    listen(42, "UIListMenu_CloseMenu", "OnUnloadMenu");
    listen(42, "UIListMenu_SelectItemText", "OnSelectText");
    assert(!se64_skse_cancel_list_open64(&st, "listmenu"));
    listen(42, "UIListMenu_SelectItem", "OnSelect");
    char text[] = "Skyrim.esm";
    se64_skse_movie_event64(&st, "UIListMenu_LoadMenu", "", 0, 0);
    se64_skse_movie_event64(&st, "UIListMenu_SelectItemText", text, 0, 0);
    text[0] = 0;
    se64_skse_movie_event64(&st, "UIListMenu_SelectItem", "7", 1, 0);
    se64_skse_movie_event64(&st, "UIListMenu_CloseMenu", "", 0, 0);
    expect("OnLoadMenu", "UIListMenu_LoadMenu", "", 0);
    expect("OnSelectText", "UIListMenu_SelectItemText", "Skyrim.esm", 0);
    expect("OnSelect", "UIListMenu_SelectItem", "7", 1);
    expect("OnUnloadMenu", "UIListMenu_CloseMenu", "", 0);
    assert(!st.queue_count);

    assert(!se64_skse_cancel_list_open64(&st, "textentrymenu"));
    st.queue_head = 127;
    st.queue_count = 127;
    assert(!se64_skse_cancel_list_open64(&st, "listmenu") && st.queue_count == 127);
    st.queue_count = 0;
    listen(99, "UIListMenu_CloseMenu", "Observer");
    assert(se64_skse_cancel_list_open64(&st, "listmenu"));
    expect("OnSelect", "UIListMenu_SelectItem", "-1", -1);
    expect("OnUnloadMenu", "UIListMenu_CloseMenu", "", 0);
    listen(99, "UIListMenu_CloseMenu", "OnUnloadMenu");
    assert(!se64_skse_cancel_list_open64(&st, "listmenu") && !st.queue_count);
    se64_skse_listener_remove64(&st, SE64_SKSE_LISTEN_MODEV, 42, 0, NULL, 0);
    se64_skse_movie_event64(&st, "UIListMenu_SelectItem", "8", 1, 0);
    assert(!st.queue_count);
    listen(42, "UITextEntryMenu_TextChanged", "OnTextChanged");
    listen(42, "UITextEntryMenu_CloseMenu", "OnUnloadMenu");
    assert(!se64_skse_cancel_list_open64(&st, "textentrymenu") && !st.queue_count);
    se64_skse_movie_event64(&st, "UITextEntryMenu_TextChanged", "搜索", 0, 0);
    se64_skse_movie_event64(&st, "UITextEntryMenu_CloseMenu", "", 0, 0);
    expect("OnTextChanged", "UITextEntryMenu_TextChanged", "搜索", 0);
    expect("OnUnloadMenu", "UITextEntryMenu_CloseMenu", "", 0);
    assert(!st.queue_count);
    pthread_mutex_destroy(&st.mu);
    puts("AIM movie event queue PASS");
}
