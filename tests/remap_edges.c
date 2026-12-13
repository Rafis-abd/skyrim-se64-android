#include "../engine/skse/se64_skse_key_edges64.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    uint8_t pad[16]={0};
    pad[5]=0x10;
    se64_skse_note_xinput_bytes64(pad);
    se64_remap_arm();
    se64_skse_note_xinput_bytes64(pad);
    assert(!se64_remap_poll(1,1)); /* still holding A */
    pad[5]=0; pad[4]=0x40;
    se64_skse_note_xinput_bytes64(pad);
    se64_skse_note_keyboard64(24,1);
    assert(se64_remap_poll(1,2)==272);
    assert(!se64_remap_poll(1,3));
    se64_remap_arm();
    se64_skse_note_keyboard64(24,0);
    assert(!se64_remap_poll(1,1));
    se64_skse_note_keyboard64(24,1);
    assert(se64_remap_poll(1,2)==24);
    int keys[]={1,271,277};
    for(int i=0;i<3;i++){
        se64_remap_arm();
        se64_remap_note(keys[i]);
        assert(se64_remap_poll(1,1)==-1);
        assert(!se64_remap_poll(1,2));
    }
    se64_remap_arm();
    assert(!se64_remap_poll(1,199));
    assert(se64_remap_poll(1,200)==-1);
    se64_remap_arm();
    se64_remap_note(276);
    assert(!se64_remap_poll(0,8));
    assert(!se64_remap_poll(1,9));
    puts("MCM key edges, held opener, cancellation, timeout and stale menu PASS");
}
