#include "options.hpp"
#include "games.hpp"
#include "menu.hpp"
#include "budget.hpp"
#include "versions.hpp"
#include "storage.hpp"
#include "quota.hpp"
#include <cJSON.h>
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <filesystem>
#include <iostream>
namespace fs=std::filesystem;
using namespace aio;
static string fixture,failOnce;
static int downloads=0;
static bool lockActive=false;
static int lockViolations=0;
extern "C" int __real_rename(const char*,const char*);
extern "C" int __wrap_rename(const char* from,const char* to) {
    if(lockActive) {
        for(auto path:{"atmosphere/package3","atmosphere/stratosphere.romfs"})
            if(from==root+path||to==root+path) {
                ++lockViolations;
                errno=EBUSY;
                return -1;
            }
    }
    if(!failOnce.empty() && failOnce==to && (string(from).find("/stage/")!=string::npos || string(to).find("/removing/")!=string::npos)) {
        failOnce.clear();
        errno=EIO;
        return -1;
    }
    return __real_rename(from,to);
}
static string load(const string& path) {
    std::ifstream in(path,std::ios::binary);
    return {std::istreambuf_iterator<char>(in),{}};
}
static string fromDisk(const Asset& a,const string& dst,Progress&) {
    ++downloads;
    fs::copy_file(fixture+a.name,dst);
    return {};
}
static string corrupt(const Asset& a,const string& dst,Progress& p) {
    fromDisk(a,dst,p);
    if(a.name=="FPSLocker.ovl") std::ofstream(dst)<<"bad";
    return {};
}
int main(int argc,char** argv) {
    assert(argc==4);
    using namespace aio::budget;
    unsigned mb=std::stoul(argv[3]);
    display=choose(mb*MiB,mb*MiB-1200*KiB);
    assert(ui().mb==mb);
    assert(remaining(4096,3072,1024)==2048);
    assert(remaining(4096,4097,0)==0 && remaining(4096,2048,2049)==0);
    assert(choose(10*MiB,3*MiB)==0 && choose(0,8*MiB)==0);
    assert(choose(5*MiB,10*MiB)==0 && choose(10*MiB,5*MiB)==1);
    testFree=required(profiles[0])-1;
    assert(!begin());
    testFree++;
    assert(begin() && task==0);
    testFree=required(ui());
    assert(begin() && task==display);
    std::cerr<<"Profile "<<mb<<" MB, TCP memory "<<network(work())/KiB
             <<" KiB, I/O "<<work().io/KiB<<" KiB, metadata "<<work().json/KiB<<" KiB\n";
    Row sampleStyle;
    sampleStyle.local="-";sampleStyle.state=Missing;
    assert(versionStyle(sampleStyle).installed==Ink::Red && versionStyle(sampleStyle).latest==Ink::Theme);
    sampleStyle.local="1.0.0";sampleStyle.state=Newer;
    assert(versionStyle(sampleStyle).installed==Ink::Grey && versionStyle(sampleStyle).latest==Ink::Green);
    sampleStyle.state=Ahead;
    assert(versionStyle(sampleStyle).installed==Ink::Yellow && versionStyle(sampleStyle).latest==Ink::Theme);
    sampleStyle.stale=true;
    assert(versionStyle(sampleStyle).installed==Ink::Theme);
    sampleStyle.stale=false;
    for(auto state:{Current,Waiting,Unknown,Staged,Failed,Different}) {
        sampleStyle.state=state;
        assert(versionStyle(sampleStyle).installed==Ink::Theme && versionStyle(sampleStyle).latest==Ink::Theme);
    }
    Release invalid;
    assert(!parse(catalog[0],string(work().json+1,' '),invalid));
    assert(!parse(catalog[0],string(2000,'['),invalid));
    fixture=string(argv[1])+"/"; root=string(argv[2])+"/";
    assert(fs::is_empty(root));
    language("es");
    assert(tr("Install")=="Install" && tr("Network error 28")=="Network error 28");
    assert(configuredMB(6)==6);
    auto heapPath=root+"config/nx-ovlloader/heap_size.bin";
    makeDirs(heapPath);
    assert(saveText(heapPath,"bad") && configuredMB(4)==4);
    uint64_t bytes=uint64_t(mb)*MiB;
    assert(saveText(heapPath,string(reinterpret_cast<char*>(&bytes),8)));
    assert(configuredMB(0)==mb && work().mb==mb);
    language("en");
    assert(tr("Install")=="Install");
    assert(parseHos("0.0.0 更新内容</h2><h3 class='v'>23.6.0（2026年")=="23.6.0");
    assert(parseHos("<h3>23.6.0（").empty());
    assert(parseHos(R"h(name="current">Ver. 21.3.0 (Released May)h")=="21.3.0");
    assert(parseHos("更新内容</h2><h3>23.6.x（").empty());
    {
        Menu menu;
        Rows list;
        list[0].state=Current;
        list[1].state=Missing;
        list[2].state=Newer;
        list[2].local="1.0.1";
        list[2].release.version="1.1.0";
        list[3].state=Staged;
        assert(!menu.back());
        menu.project(list,1);
        assert(menu.review==bit(1) && confirmLabel(list,menu.review)=="Install");
        assert(menu.back() && !menu.confirming() && !menu.selecting && !menu.accept());
        menu.project(list,0);
        assert(confirmLabel(list,menu.review)=="Reinstall");
        assert(menu.accept()==bit(0) && !menu.confirming());
        menu.batch(list);
        assert(menu.accept()==bit(2));
        menu.pressY(list);
        menu.pressY(list);
        assert(menu.selecting && !menu.confirming());
        for(int i=0;i<5;i++) menu.project(list,i);
        assert(menu.checked==(bit(0)|bit(1)|bit(2)));
        menu.project(list,2);
        menu.pressY(list);
        assert(menu.review==(bit(0)|bit(1)));
        menu.project(list,2);
        menu.pressY(list);
        assert(menu.review==(bit(0)|bit(1)));
        assert(menu.back() && menu.checked==(bit(0)|bit(1)) && menu.selecting);
        menu.batch(list);
        assert(menu.accept()==(bit(0)|bit(1)) && !menu.selecting && !menu.checked);
        menu.pressY(list);
        menu.project(list,0);
        assert(menu.back() && !menu.checked && !menu.selecting);
        std::cerr<<"OK: inline confirmation, cancellation, Y selection and installed-only batch\n";
    }
    assert(version("v1.4.1+r5")=="1.4.1+r5");
    assert(compare("1.4.1+r5","1.4.1+r4")==1 && compare("1.4.1","1.4.1+r1")==-1);
    assert(compare("1.9","1.10")==-1 && version("v1.0-beta").empty());
    assert(!safePath("../a")&&!safePath("x//y")&&!safePath("sdmc:/boot")&&!safePath("x/./y")&&!safePath("/a"));
    assert(!allowed(catalog[2],catalog[6].marker)&&!allowed(catalog[1],"bootloader/hekate_ipl.ini"));
    assert(!allowed(catalog[0],"atmosphere/config/override_config.ini"));
    Rows rows;
    Progress progress;
    assert(stableTag(R"({"tag_name":"v23.6.0","draft":false,"prerelease":false})")=="23.6.0");
    assert(stableTag(R"({"tag_name":"23.6.0","draft":true,"prerelease":false})").empty());
    assert(stableTag(R"({"tag_name":"23.6.0","draft":false,"prerelease":true})").empty());
    assert(stableTag(R"({"tag_name":"23.6.0-rc","draft":false,"prerelease":false})").empty());
    #include "options.inc"
    #include "horizon.inc"
    #include "layouts.inc"
    if(fixture=="games-only/") {
        assert(netStart());
        auto error=refreshGames(progress);
        netStop();
        if(!error.empty()) std::cerr<<error<<"\n";
        assert(error.empty() && fs::exists(base()+"versions.txt"));
        std::cout<<"OK: downloaded and validated game metadata\n";
        return 0;
    }
    if(fixture=="hos-only/") {
        assert(netStart());
        Hos info{"23.5.0",{}};
        checkHos(info,progress,CheckMode::Boot);
        std::cerr<<info.report();
        assert(!info.latest.empty() && !info.cached);
        auto tag=info.latest;
        checkHos(info,progress);
        std::cerr<<info.report();
        assert(info.latest==tag && info.cached && info.value()==tag+"*");
        checkHos(info,progress,CheckMode::Single);
        std::cerr<<info.report();
        assert(!info.cached && info.latest==tag);
        auto data=load(base()+"cache/boot/hos.txt");
        assert(data.size()<48 && data.ends_with("\n"+tag));
        netStop();
        return 0;
    }
    if(fixture=="live/") {
        assert(netStart());
        makeDirs(base()+"cache/");
        Hos checkSystem{"1.0.0",{}};
        checkHos(checkSystem,progress);
        std::cerr<<"HOS release metadata: "<<checkSystem.latest<<"\n";
        assert(checkSystem.newer());
        auto err=check(rows,progress);
        for(auto& row:rows) std::cerr<<row.release.version<<" "<<row.error<<"\n";
        assert(err.empty());
        assert(rows[6].release.file.url.starts_with("https://github.com/ppkantorski/Status-Monitor-Overlay/releases/download/"));
        assert(chooseBuild(rows[emuIndex].release,"SDR142"));
        auto res=install(rows,(1u<<N)-1,progress,fetch);
        std::cerr<<"Live install "<<progress.index<<": "<<(res.empty()?"OK":res)<<"\n";assert(res.empty());
        Progress retry;
        assert(rows[6].state==Current);
        auto again=install(rows,bit(6),retry,fetch);
        std::cerr<<"Live reinstall "<<retry.index<<": "<<(again.empty()?"OK":again)<<"\n";
        assert(again.empty()&&retry.index==6);
        netStop();
        for(auto& row:rows) assert(row.state==Current);
        assert(shaOK(root+catalog[6].marker,rows[6].release.file));
        std::cout<<"OK: live check, 16 projects installed, Status Monitor reinstalled and matches ppkantorski SHA-256\n";
        return 0;
    }
    for(int i=0;i<N;i++) {
        const auto& app=catalog[i];
        string repo=app.repo;
        std::cerr<<"Checking "<<app.title<<"\n";
        string json=load(fixture+repo.substr(repo.find('/')+1)+".json");
        Release r;
        assert(!parse(app,"{}",r));
        assert(parse(app,json,r));
        if(i==emuIndex) {
            assert(!r.file.size && r.choices.size()==7);
            for(auto& a:r.choices) assert(shaOK(fixture+a.name,a));
            assert(chooseBuild(r,"DDR200"));
        }
        assert(shaOK(fixture+r.file.name,r.file));
        rows[i].release=r;
        classify(rows[i],app);
        assert(rows[i].state==Missing);
        json.replace(json.find("sha256:"+r.file.sha),7,"xxxxxx:");
        assert(!parse(app,json,r));
        std::cerr<<app.title<<" "<<r.version<<" "<<r.file.name<<"\n";
    }
    const auto all=bit(N)-1;
    auto& emu=rows[emuIndex];
    assert(!validBatch(rows,bit(emuIndex)));
    assert(!chooseBuild(emu.release,"DDR999") && chooseBuild(emu.release,"DDR200"));
    assert(updates(rows)==0 && confirmLabel(rows,all)=="Install");
    assert(rows[2].release.file.name=="dist_ext.zip");
    assert(rows[5].release.file.url.starts_with("https://github.com/ppkantorski/ReverseNX-RT/"));
    assert(rows[7].release.file.name=="sdout.zip");
    assert(rows[8].release.file.name.starts_with("MissionControl-"));
    assert(rows[9].release.file.name=="NX-FanControl.zip");
    assert(rows[10].release.file.name=="ovlSysmodules.ovl");
    assert(rows[11].release.file.name=="QuickNTP.ovl");
    assert(rows[12].release.file.name=="ovlEdiZon.ovl");
    assert(rows[13].release.file.name=="sys-dock.zip");
    assert(!allowed(catalog[13],catalog[9].marker));
    auto run=[&](Mask m,GetFile get) {
        Progress p;
        auto e=install(rows,m,p,get);
        if(!e.empty()) std::cerr<<"#"<<p.index<<" "<<e<<"\n";
        return e;
    };
    fs::create_directories(root+"atmosphere/config");
    fs::create_directories(root+"bootloader");
    std::ofstream(root+"bootloader/hekate_ipl.ini")<<"[config]\nautoboot_list=1\n";
    assert(!canAddUpdaterEntry());
    std::ofstream(root+"bootloader/hekate_ipl.ini")<<"[config]\nautoboot_list = 0\r\n";
    assert(canAddUpdaterEntry());
    std::ofstream(root+"bootloader/hekate_ipl.ini")<<"user config";
    std::ofstream(root+"atmosphere/reboot_payload.bin")<<"custom";
    assert(run(all,corrupt)=="SHA-256 mismatch");
    for(auto& a:catalog) assert(!fs::exists(root+a.marker));
    auto monitor=root+catalog[6].marker;
    assert(rows[6].release.file.url.starts_with("https://github.com/ppkantorski/Status-Monitor-Overlay/releases/download/"));
    fs::create_directories(root+"switch/.overlays");
    std::ofstream(monitor)<<"keep me";
    assert(run(bit(2),fromDisk).empty());
    assert(load(monitor)=="keep me");
    auto payload=load(root+"payload.bin"),update=load(root+"bootloader/update.bin");
    auto nyx=load(root+"bootloader/sys/nyx.bin");
    const bool bundledBoot=!payload.empty();
    if(bundledBoot) assert(!update.empty()&&!nyx.empty());
    else assert(compare(rows[2].release.version,"2.7.0")>=0 && update.empty() && nyx.empty());
    // Simulate older versions in the result list. Only actual installs qualify.
    auto sample=rows;
    sample[2].local="1.0.0";
    sample[2].state=Newer;
    sample[9].state=Newer;
    assert(updates(sample)==bit(2));
    assert(confirmLabel(sample,bit(2))=="Reinstall");
    fs::remove(monitor);
    fs::remove(root+catalog[2].marker);
    classify(rows[2],catalog[2]);
    assert(run(bit(2)|bit(6),fromDisk).empty());
    assert(load(monitor)==load(fixture+"Status-Monitor-Overlay.ovl"));
    std::ofstream(monitor,std::ios::app)<<"different binary";
    classify(rows[6],catalog[6]);
    assert(rows[6].state==Different);
    assert(run(bit(6),fromDisk).empty());
    assert(shaOK(monitor,rows[6].release.file));
    failOnce=root+catalog[5].marker;
    assert(run(bit(4)|bit(5),fromDisk)=="SD error. Changes reverted.");
    assert(failOnce.empty()&&!pending()&&!fs::exists(root+catalog[4].marker));
    assert(run(all^bit(6),fromDisk).empty());
    assert(payload==load(root+"payload.bin"));
    if(bundledBoot) {
        assert(update==load(root+"bootloader/update.bin"));
        assert(nyx==load(root+"bootloader/sys/nyx.bin"));
    } else assert(!load(root+"bootloader/update.bin").empty() && !load(root+"bootloader/sys/nyx.bin").empty());
    assert(fs::exists(root+payloadPath)&&fs::exists(root+"config/ultrahand/lang/en.json"));
    assert(fs::exists(root+"atmosphere/contents/00FF0000B378D640/exefs.nsp"));
    assert(fs::exists(root+"config/MissionControl/missioncontrol.ini.template"));
    for(int i=0;i<N;i++) {
        assert(rows[i].state==Current);
        assert(compare(detect(catalog[i],root),rows[i].release.version)==0);
    }
    assert(fs::exists(root+"atmosphere/contents/42000000000000A0/exefs.nsp"));
    assert(validBatch(rows,all));
    assert(emu.variant=="DDR200" && fs::exists(root+stockKipm));
    auto stock=load(root+stockKipm);
    const auto beforeOC=load(root+kipm),savedDigest=load(root+stockDigest);
    assert(stock!=beforeOC && savedDigest.size()==64);
    BuildPrompt picker;
    using Act=BuildPrompt::Action;
    assert(picker.press(emu,"DDR200",false)==Act::None && picker.confirming());
    picker.cancel();
    assert(!picker.confirming() && picker.press(emu,"bad",false)==Act::None && !picker.confirming());
    for(bool multi:{false,true}) {
        assert(picker.press(emu,"DDR200",multi)==Act::None);
        assert(picker.press(emu,"DDR200",multi)==(multi?Act::Select:Act::Install));
    }
    assert(picker.press(emu,"stock",true)==Act::None && !picker.confirming());
    assert(picker.press(emu,"stock",false)==Act::None);
    assert(picker.press(emu,"DDR200",false)==Act::None && !picker.confirming());
    assert(picker.press(emu,"stock",false)==Act::None);
    assert(picker.press(emu,"stock",false)==Act::Restore);
    auto restore=[&](){Progress reset;return eraseProjects(rows,bit(emuIndex),reset);};
    fs::rename(root+stockKipm,root+stockKipm+".parked");
    assert(restore()=="Reinstall Hekate before deleting" && load(root+kipm)==beforeOC);
    fs::rename(root+stockKipm+".parked",root+stockKipm);
    assert(saveText(root+stockDigest,string(64,'0')));
    assert(restore()=="Invalid Hekate backup" && load(root+kipm)==beforeOC);
    assert(saveText(root+stockDigest,savedDigest));
    failOnce=base()+"removing/2";
    assert(restore()=="SD error. Changes reverted." && !pending() && load(root+kipm)==beforeOC && load(root+stockKipm)==stock);
    assert(restore().empty() && emu.state==Missing && load(root+kipm)==stock && !fs::exists(root+catalog[emuIndex].marker) && !fs::exists(root+"switch/sdbench.nro"));
    assert(chooseBuild(emu.release,"DDR200") && run(bit(emuIndex),fromDisk).empty());
    assert(load(root+stockKipm)==stock && load(root+stockDigest)==savedDigest);
    fs::remove(root+stockDigest);
    fs::remove(root+kipm);
    assert(restore().empty() && load(root+kipm)==stock);
    assert(chooseBuild(emu.release,"DDR200") && run(bit(emuIndex),fromDisk).empty());
    for(auto choice:builds) {
        assert(chooseBuild(emu.release,choice) && run(bit(emuIndex),fromDisk).empty());
        assert(emu.variant==choice && variantName(emu.release.file)==choice);
    }
    auto active=load(root+kipm);
    assert(run(bit(1),fromDisk).empty() && load(root+kipm)==active && load(root+stockKipm)==stock);
    assert(run(bit(2),fromDisk).empty());
    assert(!matches(rows,Newer));
    assert(selectedMask(rows,all)==all);
    assert(confirmLabel(rows,all)=="Reinstall");
    assert(selectedMask(rows,bit(4)|bit(6))==(bit(4)|bit(6)));
    for(auto& row:rows) {
        assert(versionPair(row)==row.local+" / "+row.release.version);

    }
    auto saved=load(root+catalog[4].marker);
    int before=downloads;
    auto savedBudget=testFree;
    testFree=128*KiB;
    assert(run(bit(4),fromDisk)==low);
    assert(downloads==before && !pending() && load(root+catalog[4].marker)==saved);
    testFree=savedBudget;
    auto pressure=[](const Asset& a,const string& dst,Progress& p){
        auto err=fromDisk(a,dst,p);
        budget::testFree=128*budget::KiB;
        return err;
    };
    assert(run(bit(4),pressure)==low);
    assert(!pending() && load(root+catalog[4].marker)==saved);
    testFree=savedBudget;
    assert(run(bit(4),corrupt)=="SHA-256 mismatch");
    rows[4].cached=true;
    assert(run(bit(4),corrupt)=="SHA-256 mismatch. Press +");
    rows[4].cached=false;
    auto correct=rows[4].release.version;
    rows[4].release.version="99.9.9";
    assert(run(bit(4),fromDisk).starts_with("Expected 99.9.9, got "));
    rows[4].release.version=correct;
    assert(load(root+catalog[4].marker)==saved);
    // Keep the NACP intact but damage the payload. A reinstall must fetch a fresh copy.
    std::ofstream(root+catalog[4].marker,std::ios::app)<<"damage";
    classify(rows[4],catalog[4]);
    assert(rows[4].state==Current);
    downloads=0;
    assert(run(bit(4),fromDisk).empty());
    assert(downloads==1 && saved==load(root+catalog[4].marker));
    // Simulate the OS holding both protected files open.
    auto original=load(root+"atmosphere/package3");
    auto romfs=load(root+"atmosphere/stratosphere.romfs");
    assert(!original.empty()&&!romfs.empty());
    lockActive=true;
    failOnce=root+"atmosphere/stratosphere.romfs.ultra";
    assert(run(bit(0),fromDisk)=="SD error. Changes reverted.");
    assert(!amsStaged()&&!pending()&&!lockViolations);
    assert(load(base()+"last-error.txt").find("stratosphere.romfs.ultra")!=string::npos);
    assert(load(root+"atmosphere/package3")==original);
    // Reinstall every project, including the extra fusee asset for Atmosphere.
    downloads=0;
    assert(run(selectedMask(rows,all),fromDisk).empty());
    assert(downloads==N+1 && matches(rows,Current)==(all^bit(0)) && updates(rows)==0);
    assert(!lockViolations&&amsStaged()&&rows[0].state==Staged);
    assert(!validBatch(rows,bit(0)) && selectedMask(rows,all)==(all^bit(0)));
    assert(!fs::exists(root+"switch/.packages/OneNX/package.ini") && restartReady());
    std::ofstream(base()+"PENDING")<<"test";
    assert(!restartReady());
    fs::remove(base()+"PENDING");
    assert(load(root+"atmosphere/package3.ultra")==original);
    assert(load(root+"atmosphere/stratosphere.romfs.ultra")==romfs);
    assert(load(root+"atmosphere/package3")==original);
    assert(load(root+"atmosphere/stratosphere.romfs")==romfs);
    lockActive=false;
    // Simulate the updater's two file swaps after reboot.
    for(auto item:{"atmosphere/package3","atmosphere/stratosphere.romfs"})
        fs::rename(root+item+".ultra",root+item);
    classify(rows[0],catalog[0]);
    assert(!amsStaged() && rows[0].state==Current);
    makeDirs(root+"bootloader/ini/");
    saveText(root+"bootloader/ini/0000-OneNX.ini","unrelated");
    cleanupBootEntry();
    assert(load(root+"bootloader/ini/0000-OneNX.ini")=="unrelated");
    saveText(root+"bootloader/ini/0000-OneNX.ini","[OneNX Updater]\npayload=config/ultrahand/payloads/ultrahand_updater.bin\nbootwait=0\n");
    cleanupBootEntry();
    assert(!fs::exists(root+"bootloader/ini/0000-OneNX.ini"));
    fs::remove(root+payloadPath);
    rows[7].error="TLS error";
    assert(run(bit(0),fromDisk)=="Check Ultrahand and retry");
    assert(!amsStaged()&&!pending());
    rows[7].error.clear();
    auto lang=root+"config/ultrahand/lang/en.json";
    std::ofstream(lang)<<"untouched";
    downloads=0;
    assert(run(bit(0),fromDisk).empty()&&amsStaged());
    assert(downloads==3 && fs::exists(root+payloadPath) && load(lang)=="untouched");
    for(auto item:{"atmosphere/package3","atmosphere/stratosphere.romfs"})
        fs::rename(root+item+".ultra",root+item);
    classify(rows[0],catalog[0]);
    assert(run(bit(7),fromDisk).empty() && load(lang)!="untouched");
    for(auto state:{Failed,Unknown,Waiting}) {
        auto copy=rows;
        copy[0].state=state;
        assert(!validBatch(copy,bit(0)));
        assert(selectedMask(copy,bit(0))==0);
    }
    assert(load(root+"bootloader/hekate_ipl.ini")=="user config");
    assert(load(root+"atmosphere/reboot_payload.bin")=="custom");
    assert(load(root+"bootloader/payloads/fusee.bin")==load(fixture+"fusee.bin"));
    string path=root+catalog[4].marker;
    auto data=load(path);
    auto pos=data.rfind(rows[4].release.version);
    assert(pos!=string::npos);
    data[pos]='0';
    std::ofstream(path,std::ios::binary).write(data.data(),data.size());
    classify(rows[4],catalog[4]); assert(rows[4].state==Newer);
    assert(updates(rows)==bit(4));
    // Boot reads installed rows only. Offline fixtures exercise the exact cache
    // and notification code shared with the one-shot Switch process.
    {
        Quota q;
        q.header("X-RateLimit-Remaining: 0\r\n");
        q.header("x-ratelimit-reset: 1301\r\n");
        assert(q.delay(403,"",1000)==301 && q.delay(200,"",1000)==301);
        q.header("HTTP/2 403\r\n");
        assert(q.delay(403,"forbidden",1000)==0);
        q.header("Retry-After: 120\r\n");
        assert(q.delay(429,"",1000)==120);
        q={};
        assert(q.delay(403,"API rate limit exceeded",1000)==300);
        assert(q.delay(429,"",1000)==300);
        string dir=base()+"cache/";
        makeDirs(dir);
        auto cache=[&](int i,int age){
            string repo=catalog[i].repo;
            string json=load(fixture+repo.substr(repo.find('/')+1)+".json");
            assert(saveText(dir+catalog[i].id+".json",std::to_string(time(nullptr)-age)+"\n"+json));
        };
        for(int i=0;i<N;i++) cache(i,10);
        Rows boot;
        Progress state;
        const string parked=root+"moved.ovl";
        fs::rename(root+catalog[13].marker,parked);
        assert(check(boot,state,CheckMode::Boot).empty());
        assert(boot[13].state==Waiting && updates(boot)==bit(4));
        fs::rename(parked,root+catalog[13].marker);
        assert(check(boot,state,CheckMode::Manual).empty());
        assert(boot[4].cached && updates(boot)==bit(4));
        for(auto& row:boot) assert(row.cached && !row.stale && versionPair(row).ends_with("*") && row.eligible());
        assert(boot[emuIndex].release.choices.size()==7);
        // Leave an active-looking old lock, stale entries and a missing new project.
        makeDirs(dir+"checking/");
        assert(saveText(dir+"checking/stamp",std::to_string(time(nullptr))));
        for(int i=0;i<N;i++) if(i!=emuIndex) cache(i,7200);
        fs::remove(dir+string(catalog[emuIndex].id)+".json");
        static int calls=0;
        auto get=[](const Project& a,Progress&,string& body,long long&) -> string {
            string repo=a.repo;
            body=load(fixture+repo.substr(repo.find('/')+1)+".json");
            ++calls;
            return {};
        };
        assert(check(boot,state,CheckMode::Open,get).empty() && calls==N);
        for(auto& row:boot) assert(!row.cached && !row.stale && !versionPair(row).ends_with("*") && row.eligible());
        assert(boot[emuIndex].release.choices.size()==7);
        assert(check(boot,state,CheckMode::Manual,get).empty() && calls==N);
        assert(check(boot,state,CheckMode::Single,get,4).empty() && calls==N+1);
        for(int i=0;i<N;i++) assert(boot[i].cached==(i!=4));
        assert(state.index==4);
        calls=N;
        assert(check(boot,state,CheckMode::Manual,get).empty() && calls==N);
        for(auto& row:boot) assert(row.cached && !row.stale && versionPair(row).ends_with("*"));
        cache(4,7200);
        assert(check(boot,state,CheckMode::Boot,get).empty() && calls==N+1);
        assert(!boot[4].cached && fs::exists(dir+"boot/fps.json"));
        assert(check(boot,state,CheckMode::Open,get).empty() && calls==N+1 && boot[4].cached);
        auto report=checkReport(boot,"",mb,false);
        assert(report.find("Overlay Memory: "+std::to_string(mb)+" MB")!=string::npos);
        assert(report.find("emuMMC OC")!=string::npos);
        fs::remove(dir+"boot/fps.json");
        fs::create_directory(dir+"fps.json.part");
        assert(check(boot,state,CheckMode::Open,get)=="SD cache write failed");
        assert(!boot[4].stale && !boot[4].cached && boot[4].state==Newer);
        fs::remove(dir+"fps.json.part");
        assert(check(boot,state,CheckMode::Open,get).empty());
        auto stamp=std::to_string(time(nullptr));
        assert(saveText(dir+"boot/hos.txt",stamp+"\n23.6.0"));
        Hos h{"20.0.0",{}};
        checkHos(h,state);
        assert(h.cached && h.latest=="23.6.0" && h.newer());
        std::cerr<<"OK: 0.7.0 lock ignored, cold emuMMC OC, cache stars, SD write error, two readers, profile log\n";
        boot[11].state=Newer;
        boot[11].release.version="99.0.0";
        assert(postBootAlerts(boot));
        const string alerts=root+"config/ultrahand/notifications/OneNX-";
        fs::rename(root+catalog[11].marker,parked);
        assert(notificationUpdates(boot,11)==0 && notificationUpdates(boot)==bit(4));
        assert(postBootAlerts(boot) && !fs::exists(alerts+"11.notify"));
        fs::rename(parked,root+catalog[11].marker);
        assert(postBootAlerts(boot));
        for(int i=0;i<N;i++) {
            string note=load(alerts+std::to_string(i)+".notify");
            if(i!=4 && i!=11) {assert(note.empty());continue;}
            auto obj=cJSON_Parse(note.c_str());
            assert(obj);
            auto text=cJSON_GetObjectItem(obj,"text");
            assert(cJSON_IsString(text)&&string(text->valuestring)==notice(boot,i));
            assert(string(text->valuestring).find(catalog[i].title)!=string::npos);
            assert(cJSON_IsFalse(cJSON_GetObjectItem(obj,"live")));
            assert(bool(cJSON_IsTrue(cJSON_GetObjectItem(obj,"silent")))==(i==11));
            cJSON_Delete(obj);
        }
        assert(saveText(dir+"resume",std::to_string(time(nullptr)+1200)));
        cache(4,7200);
        fs::remove(dir+string(catalog[5].id)+".json");
        auto msg=check(boot,state,CheckMode::Boot);
        assert(msg.starts_with("GitHub limit") && boot[5].state==Failed);
        assert(boot[4].stale && boot[4].cached && boot[4].error.starts_with("GitHub limit") && !boot[4].eligible() && !updates(boot));
        assert(boot[9].state==Current && versionPair(boot[4]).ends_with("*"));
        assert(postBootAlerts(boot) && !fs::exists(alerts+"4.notify") && !fs::exists(alerts+"11.notify"));
        fs::remove(dir+"resume");
        assert(saveText(dir+"boot/resume",std::to_string(time(nullptr)+1200)));
        assert(check(boot,state,CheckMode::Open,get).starts_with("GitHub limit"));
        fs::remove(dir+"boot/resume");
        std::cerr<<"OK: boot check, per-app JSON, sound, cache, 403/429 and backoff\n";
    }

    assert(selectedMask(rows,all)==all);
    fs::create_directories(root+"config/switch-aio");
    std::ofstream(root+"config/switch-aio/PENDING")<<"legacy";
    assert(pending() && !run(bit(4),fromDisk).empty());
    fs::remove(root+"config/switch-aio/PENDING");
    assert(!pending());
    std::ofstream(base()+"PENDING")<<"test";
    assert(!run(bit(4),fromDisk).empty());
    fs::remove(base()+"PENDING");
    failOnce=path;
    assert(run(bit(4),fromDisk)=="SD error. Changes reverted.");
    assert(!pending() && load(path)==data);
    assert(run(bit(4),fromDisk).empty() && rows[4].state==Current);
    bool found=false;
    for(auto& x:fs::directory_iterator(base()+"backups"))
        if(load(x.path().string()+"/old/"+catalog[4].marker)==data) found=true;
    assert(found);
    auto newer=rows;
    newer[4].release.version="0.0.1";
    classify(newer[4],catalog[4]);
    assert(newer[4].state==Ahead && validBatch(newer,bit(4)) && !(updates(newer)&bit(4)));
    Menu menu;
    menu.project(newer,4);
    assert(menu.review==bit(4) && confirmLabel(newer,menu.review)=="Reinstall");
    assert(menu.back() && !menu.accept());
    menu.pressY(rows);
    menu.project(rows,4);menu.project(rows,5);
    menu.clear();
    assert(menu.selecting && !menu.checked);
    menu.project(rows,4);menu.project(rows,5);
    menu.pressX(rows,-1);
    assert(menu.deleting && menu.review==(bit(4)|bit(5)));
    assert(menu.back() && !menu.deleting && menu.checked==(bit(4)|bit(5)));
    menu.project(rows,0);
    menu.pressX(rows,4);
    assert(!menu.confirming());
    menu.back();menu.pressX(rows,4);
    assert(menu.deleting && menu.accept()==bit(4));
    Progress del;
    assert(!eraseProjects(rows,bit(4)|bit(0),del).empty() && fs::exists(path));
    fs::create_directories(root+"SaltySD/plugins/FPSLocker");
    std::ofstream(root+"SaltySD/plugins/FPSLocker/profile")<<"settings";
    std::ofstream(root+"SaltySD/plugins/other")<<"keep";
    failOnce=base()+"removing/1";
    assert(eraseProjects(rows,bit(4)|bit(5),del)=="SD error. Changes reverted.");
    assert(failOnce.empty() && !pending() && fs::exists(path));
    string keep="[boot]\r\n#kip1=atmosphere/kips/hoc.kip\r\nkip1=atmosphere/kips/other.kip\r\n";
    string config=keep+"  KIP1 = atmosphere/kips/HOC.KIP\r\n[second]\nkip1=/atmosphere/kips/hoc.kip";
    std::ofstream(root+"bootloader/hekate_ipl.ini")<<config;
    fs::create_directories(root+"bootloader/ini");
    std::ofstream(root+"bootloader/ini/custom.ini")<<"kip1=atmosphere/kips/hoc.kip";
    assert(eraseProjects(rows,bit(2),del)=="Check Hekate boot entries");
    fs::remove(root+"bootloader/ini/custom.ini");
    failOnce=base()+"removing/2";
    assert(eraseProjects(rows,bit(2),del)=="SD error. Changes reverted.");
    assert(load(root+"bootloader/hekate_ipl.ini")==config && fs::exists(root+"atmosphere/kips/hoc.kip"));
    assert(eraseProjects(rows,bit(2),del).empty() && fs::exists(monitor));
    assert(load(root+"bootloader/hekate_ipl.ini")==keep+"[second]\n");
    assert(!fs::exists(root+"atmosphere/kips/hoc.kip") && load(root+"payload.bin")==payload);
    Mask removableSet=all&~(bit(0)|bit(1)|bit(2)|bit(7)|bit(selfIndex));
    assert(eraseProjects(rows,removableSet,del).empty());
    assert(load(root+kipm)==stock && !fs::exists(root+stockKipm));
    assert(!fs::exists(base()+"removing")&&!pending());
    assert(!fs::exists(root+"SaltySD/plugins/FPSLocker")&&load(root+"SaltySD/plugins/other")=="keep");
    for(int i=0;i<N;i++) assert(fs::exists(root+catalog[i].marker)==(i==0||i==1||i==7||i==selfIndex));
    makeDirs(base()+"lang/");
    saveText(base()+"lang/test.ini","Install=Go!\nDelete=\n");
    language("test");
    assert(tr("Install")=="Install" && tr("Delete")=="Delete");
    language("../test");assert(tr("Install")=="Install");
    Hos hos{"21.0.0","22.0.0"};
    assert(hos.newer() && postBootAlerts(rows,hos));
    auto card=root+"config/ultrahand/notifications/OneNX-HOS.notify";
    assert(load(card).find("HOS 22.0.0 available. Check compatibility before updating.")!=string::npos);
    hos.local=hos.latest;
    assert(postBootAlerts(rows,hos) && !fs::exists(card));
    std::cout<<"OK: manual downgrades, deletion, rollback, protected files, languages, HOS and restart guards\n";
    std::cout<<"OK: 16 projects, installed-only updates, single and batch reinstalls, locked AMS files, versions, checksum rejection, selection, SD backup, rollback, Status Monitor origin\n";
}
