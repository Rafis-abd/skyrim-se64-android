#include "../engine/file_mutate64.h"
#include "../engine/file_streams64.h"
#include <assert.h>
#include <sys/wait.h>

#define MAP "ControlMap_Custom.txt"
#define DIR "Documents/My Games/Skyrim Special Edition GOG"
static SeCpu cpu;
static unsigned char mem[1024];
static SeRegion region = {0x10000,sizeof mem,mem,1};
static const SeFolder64 docs = {5,"Z:\\SE64\\Documents","Documents",1};
static const SeFolders64 folders = {&docs,1,SE_FOLDER_ASCII_CASEFOLD};
static const SeFileMutate64 state = {&folders,"Z:\\SE64\\Game",NULL};
static void reset(const char *name) {
    cpu=(SeCpu){.regions=&region,.region_count=1};
    cpu.r[4]=region.base;
    cpu.r[1]=region.base+64;
    strcpy((char*)mem+64,name);
}
static void save(int value) {
    reset(MAP);
    char leaf[260]; uint32_t error;
    int fd=se_stream64_folder_parent(&cpu,&folders,cpu.r[1],leaf,&error);
    assert(fd>=0 && !error);
    int file=openat(fd,leaf,O_CREAT|O_EXCL|O_WRONLY,0600);
    assert(file>=0 && write(file,&value,sizeof value)==sizeof value);
    close(file);close(fd);
}
static void check(int value) {
    reset(MAP);
    int got=0,fd=open(DIR "/" MAP,O_RDONLY);
    assert(fd>=0 && read(fd,&got,sizeof got)==sizeof got && got==value);
    close(fd);
}
int main(int argc,char **argv) {
    if(argc==2){check(atoi(argv[1]));return 0;}
    char tmp[]="/tmp/control20-XXXXXX";
    assert(mkdtemp(tmp)&&!chdir(tmp));
    assert(!mkdir("Documents",0700)&&!mkdir("Documents/My Games",0700)&&!mkdir(DIR,0700));
    save(1);
    const char *names[]={MAP,"Z:\\SE64\\Game\\" MAP,".\\controlmap_custom.txt",SE_SAVE_CONTROLMAP_PROFILE_PATH64};
    for(int i=0;i<4;i++){
        check(i+1);
        reset(names[i]);
        int rc=se_delete_file_a_import(&cpu,&state);
        fprintf(stderr,"delete %d rc=%d\n",i,rc);
        assert(!rc && cpu.r[0]==1);
        reset(MAP);
        assert(!se_delete_file_a_import(&cpu,&state)&&!cpu.r[0]&&cpu.last_error==2);
        save(i+2);
        pid_t child=fork();
        assert(child>=0);
        if(!child){
            char arg[]={(char)('2'+i),0};
            execl("/proc/self/exe","control_delete",arg,(char*)NULL);
            _exit(1);
        }
        int status;
        assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
    }
    check(5);
    reset("Other.txt");
    assert(se_delete_file_a_import(&cpu,&state)==SE_TARGET);
    assert(!chmod(DIR "/" MAP,0400));
    reset(MAP);
    assert(!se_delete_file_a_import(&cpu,&state)&&!cpu.r[0]&&cpu.last_error==5);
    check(5);
    puts("ControlMap profile PASS");
}
