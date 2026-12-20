// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi. Reboot dispatch adapted from Ultrahand and Studious Pancake.
#include "sd.hpp"
#include "storage.hpp"
#include "budget.hpp"
#include <dirent.h>
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <strings.h>
#ifdef __SWITCH__
#include <switch.h>
#include "ams_bpc.h"
#include "rtc_r2p.hpp"
#endif
namespace aio {
constexpr size_t limit=0x24000;
static bool nonempty(const string& path,size_t maxBytes) {
    struct stat s{};
    return !stat(path.c_str(),&s) && S_ISREG(s.st_mode) && s.st_size>0 && size_t(s.st_size)<=maxBytes;
}
bool restartReady() {
    if(pending()) return false;
    if(!amsStaged()) return true;
    for(auto name:amsFiles) if(!nonempty(root+name+".ultra",32*1024*1024)) return false;
    return nonempty(root+payloadPath,limit);
}
// Inserting the first entry must not shift a configured automatic target.
bool canAddUpdaterEntry() {
    const auto path=root+"bootloader/hekate_ipl.ini";
    struct stat st{};
    if(stat(path.c_str(),&st)) return errno==ENOENT;
    auto text=loadText(path,32768);
    if(text.size()!=size_t(st.st_size)) return false;
    text.erase(std::remove_if(text.begin(),text.end(),[](char c){return c==' '||c=='\t'||c=='\r';}),text.end());
    for(size_t i=0;(i=text.find("autoboot_list=",i))!=string::npos;) {
        i+=14;
        if(i>=text.size() || text[i]!='0' || (i+1<text.size() && text[i+1]!='\n')) return false;
    }
    return true;
}
#ifdef __SWITCH__
static bool directPayload() {
    if(!budget::room(limit+64*budget::KiB)) return false;
    auto buffer=aligned_alloc(0x1000,limit);
    if(!buffer) return false;
    memset(buffer,0xff,limit);
    bool ok=false;
    if(auto f=fopen((root+payloadPath).c_str(),"rb")) {
        auto n=fread(buffer,1,limit,f);
        ok=n && fgetc(f)==EOF && !ferror(f);
        fclose(f);
    }
    if(ok && R_SUCCEEDED(amsBpcInitialize())) {
        ok=R_SUCCEEDED(amsBpcSetRebootPayload(buffer,limit));
        amsBpcExit();
    } else ok=false;
    free(buffer);
    return ok;
}
// Target only entry 1 in Hekate's sorted secondary INI list. Never guess an
// index when a pre-existing entry could sort first or hide the new entry.
static bool hekatePayload() {
    if(R_FAILED(splInitialize())) return false;
    u64 ams=0;
    bool supported=R_SUCCEEDED(splGetConfig(static_cast<SplConfigItem>(65000),&ams)) && (ams>>48)>=0x106;
    splExit();
    if(!supported || !canAddUpdaterEntry() || version(detect(catalog[1],root)).empty()) return false;
    string dir=root+"bootloader/ini/",name="0000-OneNX.ini";
    makeDirs(dir);
    const bool present=exists(dir+name);
    if(present && loadText(dir+name,256)!=updaterConfig) return false;
    auto d=opendir(dir.c_str());
    if(!d) return false;
    int count=0;
    bool ok=true;
    while(true) {
        errno=0;
        auto e=readdir(d);
        if(!e) {if(errno) ok=false;break;}
        string entry=e->d_name;
        if(entry=="."||entry=="..") continue;
        if(entry==name) continue;
        if(++count>7 || entry<name || strcasecmp(entry.c_str(),name.c_str())<0) ok=false;
    }
    closedir(d);
    if(!ok || R_FAILED(i2cInitialize())) return false;
    if(!present && !saveText(dir+name,updaterConfig)) {i2cExit();return false;}
    Max77620Rtc::rtc_reboot_reason_t rr{};
    rr.dec.reason=Max77620Rtc::REBOOT_REASON_SELF;
    rr.dec.autoboot_idx=1;
    rr.dec.autoboot_list=1;
    ok=Max77620Rtc::Reboot(&rr);
    i2cExit();
    if(!ok&&!present) remove((dir+name).c_str());
    return ok;
}
string restartConsole() {
    if(!restartReady()) return "Check PENDING and updater files";
    if(R_FAILED(spsmInitialize())) return "Restart service unavailable";
    if(amsStaged()) {
        SetSysProductModel model=SetSysProductModel_Invalid;
        setsysGetProductModel(&model);
        bool original=model==SetSysProductModel_Nx||model==SetSysProductModel_Copper;
        bool revised=model==SetSysProductModel_Iowa||model==SetSysProductModel_Hoag||
            model==SetSysProductModel_Calcio||model==SetSysProductModel_Aula;
        if(!(original?directPayload():(revised && hekatePayload()))) {
            spsmExit();
            return "Cannot launch the updater";
        }
    }
    fsdevUnmountAll();
    auto rc=spsmShutdown(true);
    spsmExit();
    if(R_SUCCEEDED(rc)) svcSleepThread(3000000000LL);
    fsdevMountSdmc();
    return "Restart failed";
}
#endif
}
