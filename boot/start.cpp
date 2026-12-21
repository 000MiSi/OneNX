// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#include <switch.h>
#include "options.hpp"
#include <ctime>
namespace {
bool ready=false;
void pauseSeconds(int n){svcSleepThread(s64(n)*1000000000LL);}
}
extern "C" {
void __libnx_init_time(void);
u32 __nx_applet_type=AppletType_None;
u32 __nx_fs_num_sessions=1;
void __libnx_initheap(void) {
    alignas(4096) static u8 heap[0xC0000];
    extern void *fake_heap_start,*fake_heap_end;
    fake_heap_start=heap;
    fake_heap_end=heap+sizeof(heap);
}
void __appInit(void) {
    if(R_FAILED(smInitialize())) return;
    if(R_SUCCEEDED(setsysInitialize())) {
        SetSysFirmwareVersion fw{};
        if(R_SUCCEEDED(setsysGetFirmwareVersion(&fw)))
            hosversionSet(MAKEHOSVERSION(fw.major,fw.minor,fw.micro));
        setsysExit();
    }
    if(R_FAILED(timeInitialize())) return;
    __libnx_init_time();
    if(R_FAILED(fsInitialize()) || R_FAILED(fsdevMountSdmc())) return;
    ready=true;
}
void __appExit(void) {
    if(!ready) return;
    fsdevUnmountAll();
    fsExit();
    timeExit();
    smExit();
}
}
int main() {
    using namespace aio;
    if(!ready) return 0;
    cleanupBootEntry();
    auto settings=readOptions();
    if(!settings.boot) {clearDisabledAlerts(settings);return 0;}
    if(pending()) return 0;
    // Poll immediately. Only an offline console spends time waiting for an IP.
    bool connected=false;
    for(int elapsed=0;elapsed<60;++elapsed) {
        if(R_SUCCEEDED(nifmInitialize(NifmServiceType_User))) {
            u32 ip=0;
            connected=R_SUCCEEDED(nifmGetCurrentIpAddress(&ip)) && ip;
            nifmExit();
        }
        if(connected) break;
        pauseSeconds(1);
    }
    if(!connected) return 0;
    pauseSeconds(settings.delay);
    settings=readOptions();
    if(!settings.boot || !settings.notifications) clearDisabledAlerts(settings);
    if(!settings.boot || pending()) return 0;
    language();
    if(!netStart()) return 0;
    Rows rows;
    Progress progress;
    static bool first=true;
    check(rows,progress,CheckMode::Boot,nullptr,-1,[](const Rows& list,int index){
        if(!pending()) postBootRow(list,index,first);
    });
    settings=readOptions();
    Hos hos{localHos(),{}};
    if(settings.boot && settings.hos && !pending()) checkHos(hos,progress,CheckMode::Boot);
    netStop();
    if(!pending()) postBootHos(hos,first);
    return 0;
}
