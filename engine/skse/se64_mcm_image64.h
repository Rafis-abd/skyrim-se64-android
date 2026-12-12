#pragma once
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include "se64_skse_offsets64.h"

typedef struct Se64SkseUiArg64 { uint8_t type; uint8_t b; double num; char *s; } Se64SkseUiArg64; /* type: GFXV_VT_* */
typedef struct Se64SkseUiOp64 { uint8_t kind; char menu[64]; char *target; uint32_t argc; Se64SkseUiArg64 *args; } Se64SkseUiOp64;

/* The affected MCM calls unloadCustomContent before loadMovie. Preserve
 * that cleanup for this specific logo without loading the suspect DDS.
 * Borrowed copy only: the queue still owns the original arguments. */
static inline int se64_mcm_logo_cleanup(const Se64SkseUiOp64 *op, Se64SkseUiOp64 *cleanup) {
    if (op->kind != 1 || strcmp(op->menu,"Journal Menu") || !op->target ||
        strcmp(op->target,"_root.ConfigPanelFader.configPanel.loadCustomContent") ||
        op->argc != 1 || !op->args || op->args[0].type != SE64_SKSE_GFXV_VT_STRING ||
        !op->args[0].s) return 0;
    char path[64];
    const char *src = op->args[0].s;
    size_t len = strnlen(src,sizeof path);
    if (len == sizeof path) return 0;
    for (size_t i=0;i<=len;i++) path[i] = src[i]=='\\' ? '/' : src[i];
    if (strcasecmp(path,"skyui/ia/immersivearmors.dds") &&
        strcasecmp(path,"interface/skyui/ia/immersivearmors.dds")) return 0;
    *cleanup = *op;
    cleanup->target = "_root.ConfigPanelFader.configPanel.unloadCustomContent";
    cleanup->args = NULL;
    cleanup->argc = 0;
    return 1;
}
