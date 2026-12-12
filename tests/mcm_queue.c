/* Host boundary test. No GFx execution or physical Back input. */
#include "../engine/skse/se64_skse64.h"
#include <assert.h>

#define PANEL "_root.ConfigPanelFader.configPanel."
#define LOAD PANEL "loadCustomContent"
#define UNLOAD PANEL "unloadCustomContent"

static void enqueue(const char *target, const char *source) {
    Se64SkseUiOp64 op = {1, "Journal Menu", strdup(target), 0, NULL};
    if (source) {
        op.args = calloc(1, sizeof(*op.args));
        op.argc = 1;
        op.args->type = SE64_SKSE_GFXV_VT_STRING;
        op.args->s = strdup(source);
    }
    se64_skse_ui_push64(&op);
    assert(!op.target && !op.args);
}

int main(void) {
    const char *logo = "skyui/ia/immersivearmors.dds";
    const char *splash = "skyui/mcm_splash.swf";
    const char *sources[] = {splash, NULL, logo, NULL, splash, NULL};
    Se64SkseUiOp64 op, cleanup;
    for (unsigned i = 0; i < 6; i++)
        enqueue(sources[i] ? LOAD : UNLOAD, sources[i]);
    for (unsigned i = 0; i < 6; i++) {
        assert(se64_skse_ui_pop64(&op));
        int skip = se64_mcm_logo_cleanup(&op, &cleanup);
        assert(skip == (i == 2));
        const Se64SkseUiOp64 *call = skip ? &cleanup : &op;
        if (sources[i] == splash) {
            assert(!strcmp(call->target, LOAD) && call->argc == 1);
            assert(!strcmp(call->args->s, splash));
        } else {
            assert(!strcmp(call->target, UNLOAD) && !call->argc && !call->args);
        }
        se64_skse_ui_op_free64(&op);
    }
    assert(!se64_skse_ui_pop64(&op) && !se64_skse_uiq_dropped);
    puts("SWF / unload / IA cleanup / unload / SWF reopen / unload PASS");
}
