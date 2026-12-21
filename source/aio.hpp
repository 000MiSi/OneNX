// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace aio {
using std::string;
using Mask = uint32_t;
enum Kind { Atmos, Hekate, Horizon, Salty, Overlay, Ultra, Mission, Fan, Dock, Emu, Self };
struct Project {
    const char *id, *title, *repo, *asset, *marker;
    Kind kind;
};
// Display order and the bit positions used by the selection masks.
inline constexpr Project catalog[] = {
    {"ams","Atmosphère","Atmosphere-NX/Atmosphere","","atmosphere/package3",Atmos},
    {"hekate","Hekate","CTCaer/hekate","","bootloader/update.bin",Hekate},
    {"hoc","Horizon OC","Horizon-OC/Horizon-OC","dist_ext.zip","switch/.overlays/horizon-oc-overlay.ovl",Horizon},
    {"salty","SaltyNX","masagrator/SaltyNX","SaltyNX.zip","SaltySD/saltynx_core.elf",Salty},
    {"fps","FPSLocker","masagrator/FPSLocker","FPSLocker.ovl","switch/.overlays/FPSLocker.ovl",Overlay},
    {"rnx","ReverseNX-RT","ppkantorski/ReverseNX-RT","ReverseNX-RT-ovl.ovl","switch/.overlays/ReverseNX-RT-ovl.ovl",Overlay},
    {"monitor","Status Monitor","ppkantorski/Status-Monitor-Overlay","Status-Monitor-Overlay.ovl","switch/.overlays/Status-Monitor-Overlay.ovl",Overlay},
    {"ultra","Ultrahand","ppkantorski/Ultrahand-Overlay","sdout.zip","switch/.overlays/ovlmenu.ovl",Ultra},
    {"mc","MissionControl","ndeadly/MissionControl","","atmosphere/contents/010000000000bd00/exefs.nsp",Mission},
    {"fan","NX-FanControl","Lightos1/NX-FanControl","NX-FanControl.zip","switch/.overlays/NX-FanControl.ovl",Fan},
    {"modules","ovl-sysmodules","ppkantorski/ovl-sysmodules","ovlSysmodules.ovl","switch/.overlays/ovlSysmodules.ovl",Overlay},
    {"ntp","QuickNTP","ppkantorski/QuickNTP","QuickNTP.ovl","switch/.overlays/QuickNTP.ovl",Overlay},
    {"edizon","EdiZon-Overlay","proferabg/EdiZon-Overlay","ovlEdiZon.ovl","switch/.overlays/ovlEdiZon.ovl",Overlay},
    {"dock","sys-dock","masagrator/sys-dock","sys-dock.zip","switch/.overlays/sys-dock-overlay.ovl",Dock},
    {"emmc","emuMMC OC","dominatorul/emummc-overclocking","","atmosphere/emummc.kip",Emu},
    {"onenx","OneNX","000MiSi/OneNX","","switch/.overlays/OneNX.ovl",Self}
};
inline constexpr int N = std::size(catalog);
static_assert(N < 32);
constexpr Mask bit(int i) { return 1u << i; }
struct Asset { string name, url, sha; size_t size=0; };
inline constexpr int emuIndex=14, selfIndex=15;
static_assert(catalog[emuIndex].kind==Emu && catalog[selfIndex].kind==Self);
inline constexpr auto bootModule="atmosphere/contents/4200004F4E454E58/exefs.nsp";
inline constexpr auto bootFlag="atmosphere/contents/4200004F4E454E58/flags/boot2.flag";
inline constexpr auto alertIcon="config/ultrahand/assets/notifications/OneNX.rgba";
inline constexpr auto kipm="bootloader/sys/emummc.kipm";
inline constexpr auto stockKipm="config/onenx/stock/emummc.kipm";
inline constexpr auto stockDigest="config/onenx/stock/emummc.kipm.sha256";
inline constexpr const char* builds[]={"DDR166","DDR200","DDR250","SDR142","SDR166","SDR204","SDR250"};
struct Release { string version; Asset file, fusee; std::vector<Asset> choices; };
string variantName(const Asset&);
string emuVersion(const string& path,string& build);
bool chooseBuild(Release&,const string&);
enum State { Waiting, Current, Newer, Missing, Different, Unknown, Ahead, Failed, Staged };
struct Row {
    string local, error, variant;
    Release release;
    State state=Waiting;
    bool stale=false,cached=false;
    bool eligible() const { return !stale && (state==Newer || state==Missing || state==Different || state==Current || state==Ahead); }
};
using Rows = std::array<Row,N>;
Mask matches(const Rows&,State);
Mask selectedMask(const Rows&,Mask selection);
string versionPair(const Row&);
Mask updates(const Rows&);
Mask notificationUpdates(const Rows&,int only=-1);
string confirmLabel(const Rows&, Mask);
bool amsStaged();
inline constexpr auto payloadPath="config/ultrahand/payloads/ultrahand_updater.bin";
extern string root;
inline string base() { return root+"config/onenx/"; }
string version(string raw);
int compare(const string& a,const string& b);
string detect(const Project&,const string& sd);
bool parse(const Project&,const string& json,Release&);
void classify(Row&,const Project&);
bool safePath(const string&);
bool allowed(const Project&,const string&);
string fileDigest(const string& path,size_t expected);
bool shaOK(const string& path,const Asset& a);
bool pending();
bool validBatch(const Rows&, Mask);
enum Phase { Connecting, Downloading, Verifying, Extracting, Saving, Applying, Restoring };
struct Progress {
    std::atomic<Phase> phase{Connecting};
    std::atomic<bool> stop{false};
    std::atomic<int> index{-1}, percent{-1};
    std::atomic<bool> applying{false};
};
using GetFile = string (*)(const Asset&,const string&,Progress&);
string install(Rows&, Mask, Progress&, GetFile);
string fetch(const Asset&, const string&, Progress&);
enum class CheckMode { Open, Manual, Boot, Single };
using MetadataRequest=string (*)(const Project&,Progress&,string&,long long&);
using RowReady=void (*)(const Rows&,int);
string check(Rows&,Progress&,CheckMode mode=CheckMode::Open,MetadataRequest get=nullptr,int only=-1,RowReady ready=nullptr);
unsigned configuredMB(unsigned fallback);
string checkReport(const Rows&,const string&,unsigned configured,bool boot);
string notice(const Rows&,int);
struct Hos { string local,latest; bool cached=false;
    string source{};
    string value() const { return latest.empty()?"?":latest+(cached?"*":""); }
    string alert() const {return "HOS "+latest+" available. Check compatibility before updating."; }
    string report() const {return "HOS Version "+local+" / "+value()+" "+source+"\n";}
    bool newer() const {return compare(local,latest)==-1;} };
string parseHos(const string&);
string stableTag(const string&);
string localHos();
void checkHos(Hos&,Progress&,CheckMode mode=CheckMode::Open);
bool postBootRow(const Rows&,int,bool&);
bool postBootHos(const Hos&,bool);
bool postBootAlerts(const Rows&,const Hos& hos={});
void language(string code="");
string tr(const string&);
string eraseProjects(Rows&,Mask,Progress&);
bool restartReady();
void cleanupBootEntry();
bool canAddUpdaterEntry();
string restartConsole();
bool netStart();
void netStop();
}
