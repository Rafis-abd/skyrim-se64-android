#include <assert.h>
#include "../engine/skse/se64_mcm_image64.h"
int main(void){
    Se64SkseUiArg64 arg={.type=SE64_SKSE_GFXV_VT_STRING,.s="skyui/ia/immersivearmors.dds"};
    Se64SkseUiOp64 op={1,"Journal Menu","_root.ConfigPanelFader.configPanel.loadCustomContent",1,&arg},out;
    assert(se64_mcm_logo_cleanup(&op,&out));
    assert(!strcmp(out.target,"_root.ConfigPanelFader.configPanel.unloadCustomContent"));
    assert(!out.argc && !out.args && op.argc==1 && op.args==&arg);
    arg.s="Interface\\SkyUI\\IA\\ImmersiveArmors.DDS";
    assert(se64_mcm_logo_cleanup(&op,&out));
    op.kind=2;assert(!se64_mcm_logo_cleanup(&op,&out));op.kind=1;
    op.argc=0;assert(!se64_mcm_logo_cleanup(&op,&out));op.argc=1;
    arg.type=3;assert(!se64_mcm_logo_cleanup(&op,&out));arg.type=4;
    char *paths[]={"skyui/mcm_splash.swf","skyui/ia/other.dds","skyui/ia/immersivearmors.dds.bak",NULL};
    for(unsigned i=0;i<4;i++){arg.s=paths[i];assert(!se64_mcm_logo_cleanup(&op,&out));}
    arg.s="skyui/ia/immersivearmors.dds";
    strcpy(op.menu,"HUD Menu");assert(!se64_mcm_logo_cleanup(&op,&out));
    strcpy(op.menu,"Journal Menu");op.target="other.loadCustomContent";assert(!se64_mcm_logo_cleanup(&op,&out));
}
