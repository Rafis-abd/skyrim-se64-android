#include "../engine/hid_sets64.h"
#include <sys/stat.h>
#include <assert.h>
#include <unistd.h>
int main(void){
 char path[]="/tmp/hid-XXXXXX";
 assert(mkdtemp(path) && !chdir(path));
 SeHidNativeSnapshot64 snap={.raw_path=".",.bus_path="."};
 static unsigned char mem[512];
 SeRegion r={0x10000,sizeof mem,mem,1};
 unsigned char guid[]={0xb2,0x55,0x1e,0x4d,0x6f,0xf1,0xcf,0x11,0x88,0xcb,0,0x11,0x11,0,0,0x30};
 memcpy(mem+128,guid,16);
 SeHidSets64 sets={0};
 for(int i=0;i<130;i++){
  if(i==1) assert(!mkdir("device",0700));
  SeCpu c={.regions=&r,.region_count=1};
  c.r[4]=r.base;c.r[1]=r.base+128;c.r[9]=0x16;
  assert(!se_hid_get_class_devs_import(&c,&sets,se_hid_android_projection64,&snap));
  assert(snap.raw_count==(i!=0) && snap.bus_count==(i!=0));
  uint64_t h=c.r[0],out=r.base+192;
  c.r[4]=r.base;c.r[1]=h;c.r[8]=r.base+128;c.r[9]=0;
  memcpy(mem+40,&out,8);mem[192]=32;
  assert(!se_hid_enum_interfaces_import(&c,&sets)&&!c.r[0]&&c.last_error==259);
  assert(se_hid_set_close64(&sets,h)&&!se_hid_set_close64(&sets,h));
 }
 assert(sets.count==1 && se_hid_native_inventory64(&snap)==1);
 snap.raw_path="absent";
 assert(se_hid_android_projection64(&snap)<0);
 puts("HID projection and hotplug PASS");
}
