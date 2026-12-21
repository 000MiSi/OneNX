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
    // Allow the launcher to finish its boot cleanup and the network to settle.
    auto settings=readOptions();
    if(!settings.boot) {cleanupBootEntry();clearDisabledAlerts(settings);return 0;}
    pauseSeconds(settings.delay);
    settings=readOptions();
    if(!settings.boot) {cleanupBootEntry();clearDisabledAlerts(settings);return 0;}
    makeDirs(base());
    cleanupBootEntry();
    language();
    const auto selected=configuredMB(hosversionAtLeast(21,0,0)?4:hosversionAtLeast(20,0,0)?6:8);
    Rows rows;
    Hos hos{localHos(),{}};
    auto report=[&](const string& text) {
        auto log=checkReport(rows,text,selected,true);
        log+=hos.report();
        const Mask mask=notificationUpdates(rows);
        for(int i=0;i<N;i++) if(mask&bit(i)) log+=notice(rows,i)+"\n";
        saveText(base()+"boot.log",log);
    };
    if(pending()) {report("Recovery pending");return 0;}
    if(R_SUCCEEDED(nifmInitialize(NifmServiceType_User))) {
        u32 ip=0;
        for(int i=0;i<12;i++) {
            if(R_SUCCEEDED(nifmGetCurrentIpAddress(&ip)) && ip) break;
            pauseSeconds(5);
        }
        nifmExit();
    }
    if(!netStart()) {report("Network unavailable");return 0;}
    Progress progress;
    auto status=check(rows,progress,CheckMode::Boot);
    settings=readOptions();
    if(settings.boot && settings.hos) checkHos(hos,progress,CheckMode::Boot);
    netStop();
    if(!pending() && !postBootAlerts(rows,hos)) status="Cannot write notification";
    report(status);
    return 0;
}
