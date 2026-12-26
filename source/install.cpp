// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#include "aio.hpp"
#include "budget.hpp"
#include <memory>
#include <new>
#ifdef __SWITCH__
#include <switch.h>
#endif
#include "sd.hpp"
#include <minizip/unzip.h>
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <strings.h>
#include <ctime>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

namespace aio {
using std::vector;
static bool spaceFor(uint64_t bytes) {
    struct statvfs v{};
    if(statvfs(root.c_str(),&v)!=0) return true; // I/O errors are also checked when writing.
    return uint64_t(v.f_bavail)*v.f_frsize>=bytes+1024*1024;
}
static bool parents(const string& file) {
    if(exists(file.substr(0,file.rfind('/')))) return true;
    for(size_t i=root.size();(i=file.find('/',i))!=string::npos;i++) {
        auto dir=file.substr(0,i);
        if(mkdir(dir.c_str(),0777)!=0 && errno!=EEXIST) return false;
    }
    return true;
}
bool safePath(const string& s) {
    if(s.empty()||s.size()>215||s.front()=='/'||s.back()=='/'||
       s.find("//")!=string::npos||s.find("..")!=string::npos) return false;
    for(unsigned char c:s)
        if(!(c>='a'&&c<='z')&&!(c>='A'&&c<='Z')&&!(c>='0'&&c<='9')&&
           !strchr("._-/+",c)) return false;
    return s.find("./")==string::npos && s.back()!='.';
}
bool allowed(const Project& app,const string& s) {
    if(!safePath(s)) return false;
    if(s==app.marker) return true;
    switch(app.kind) {
    case Emu: return s==kipm || s=="switch/sdbench.nro";
    case Atmos:
        return s.starts_with("atmosphere/config_templates/") || s=="atmosphere/hbl.nsp" ||
            s=="atmosphere/hbl_html/accessible-urls/accessible-urls.txt" ||
            s=="atmosphere/stratosphere.romfs"||s=="hbmenu.nro"||
            s=="switch/daybreak.nro"||s=="switch/haze.nro"||s=="switch/reboot_to_payload.nro";
    case Hekate:
        return s.starts_with("bootloader/sys/")||s=="bootloader/res/icon_payload.bmp"||
               s=="bootloader/res/icon_switch.bmp";
    case Horizon:
        return s=="payload.bin"||s=="bootloader/update.bin"||s=="bootloader/sys/nyx.bin"||
               s=="switch/Benchmark-Toolbox.nro"||s=="config/horizon-oc/profiles/README.ini"||
               s=="atmosphere/kips/hoc.kip" || s=="atmosphere/exosphere.bin" ||
               s=="config/ultrahand/assets/notifications/hoc.rgba"||
               (s.starts_with("config/horizon-oc/lang/")&&s.ends_with(".json")) ||
               (s.starts_with("config/horizon-oc/")&&s.ends_with(".ini.template")) ||
               s.starts_with("atmosphere/contents/00FF0000636C6BFF/");
    case Salty:
        return s.starts_with("atmosphere/contents/0000000000534C56/") ||
               s.starts_with("atmosphere/exefs_patches/SaltyNX_Fixes/") ||
               (s.starts_with("SaltySD/saltynx_")&&s.ends_with(".elf")) ||
               s=="SaltySD/exceptions.txt"||s=="SaltySD/flags/log.flag";
    case Mission:
        return s.starts_with("atmosphere/contents/010000000000bd00/")||
            s=="config/MissionControl/missioncontrol.ini.template"||
            (s.ends_with(".ips") && (s.starts_with("atmosphere/exefs_patches/bluetooth_patches/")||
             s.starts_with("atmosphere/exefs_patches/btm_patches/")||
             s.starts_with("atmosphere/exefs_patches/hid_patches/")));
    case Dock:
        return s=="atmosphere/contents/42000000000000A0/exefs.nsp" ||
               s=="atmosphere/contents/42000000000000A0/flags/boot2.flag" ||
               s=="atmosphere/contents/42000000000000A0/toolbox.json";
    case Fan:
        return s.starts_with("atmosphere/contents/00FF0000B378D640/");
    case Ultra:
        return s==payloadPath || s=="switch/Ultrahand-Reload/Ultrahand-Reload.nro"||
            s=="config/ultrahand/flags/NTP_SYNC_PENDING.flag"||
            s=="config/ultrahand/.sounds/default.zip"||
            (s.starts_with("config/ultrahand/sounds/")&&s.ends_with(".wav"))||
            (s.starts_with("config/ultrahand/lang/")&&s.ends_with(".json"))||
            (s.starts_with("config/ultrahand/themes/")&&s.ends_with(".ini"))||
            (s.starts_with("config/ultrahand/assets/")&&s.ends_with(".rgba"))||
            (s.starts_with("config/ultrahand/wallpapers/")&&s.ends_with(".rgba"))||
            s.starts_with("atmosphere/contents/420000000007E51A/")||
            s.starts_with("atmosphere/contents/420000000007E51B/")||
            (s.starts_with("atmosphere/exefs_patches/audio_mastervolume/")&&s.ends_with(".ips"));
    case Self: return s==bootModule || s==bootFlag || s==alertIcon;
    case Overlay: return false;
    }
    return false;
}
static bool skip(const Project& app,const string& file) {
    // A OneNX release also carries documentation. Never install arbitrary ZIP paths.
    if(app.kind==Self) return !allowed(app,file);
    if(app.kind==Ultra && (file==alertIcon || file==catalog[selfIndex].marker)) return true;
    // Do not change boot flags disabled by the user or overwrite a custom payload.
    if(file.ends_with("/flags/boot2.flag")&&exists(root+app.marker)&&app.kind!=Ultra) return true;
    if(app.kind==Salty&&(file=="SaltySD/exceptions.txt"||file=="SaltySD/flags/log.flag")&&exists(root+app.marker)) return true;
    if(app.kind==Atmos&&file=="atmosphere/reboot_payload.bin") return true;
    // Status Monitor is always sourced separately from ppkantorski.
    if(app.kind==Horizon&&(!strcasecmp(file.c_str(),"switch/.overlays/Status-Monitor-Overlay.ovl")||
       (file=="config/horizon-oc/profiles/README.ini"&&exists(root+file)))) return true;
    if(app.kind==Hekate && file.starts_with("hekate_ctcaer_")&&file.ends_with(".bin")) return true;
    return false;
}
struct Batch {
    string dir,stage,old;
    vector<string> files;
    const size_t chunk=budget::work().io;
    std::unique_ptr<char[]> scratch{new(std::nothrow) char[chunk]};
    size_t total=0;
    string error;
    unsigned hocBootMask=0;
    bool hocSharesBoot=false,keepEmu=false;
    string deferred;
    bool add(const string& s) {
        if(files.size()>=384||!safePath(s)) return false;
        for(auto& x:files) if(strcasecmp(x.c_str(),s.c_str())==0) return false;
        if(!parents(stage+s)) return false;
        files.push_back(s);
        return true;
    }
    bool committed=false;
    ~Batch() {
        if(!committed) for(auto& s:files) remove((stage+s).c_str());
        if(!dir.empty()) remove((dir+"download.part").c_str());
    }
};
// Allow documentation alongside the SD tree without copying it to the card.
static bool documentation(const string& path) {
    const auto dot=path.find('.');
    if(dot!=string::npos && strcasecmp(path.c_str()+dot,".md") && strcasecmp(path.c_str()+dot,".txt")) return false;
    const auto base=path.substr(0,dot);
    for(auto stem:{"README","LICENSE","CHANGELOG","NOTICE","COPYING","CREDITS"})
        if(!strcasecmp(base.c_str(),stem)) return true;
    return false;
}
static string leaf(const string& path) {
    return path.substr(path.rfind('/')+1,36);
}
// Only strip one known wrapper, consistently across the entire archive.
// Never search by basename or redirect a file from an arbitrary directory.
static bool normalizeEntry(string& path,string& prefix,bool& started) {
    if(path.starts_with("./")) path.erase(0,2);
    if(!safePath(path)) return false;
    if(path.find('/')==string::npos && documentation(path)) {path.clear();return true;}
    if(!started) {
        started=true;
        const auto top=path.substr(0,path.find('/')+1);
        for(auto name:{"sd/","sdcard/","sdroot/","sd-root/","sdout/","dist/","dist_ext/"})
            if(!strcasecmp(top.c_str(),name)) {prefix=top;break;}
    }
    if(!path.starts_with(prefix)) return false;
    path.erase(0,prefix.size());
    if(!safePath(path)) return false;
    if(path.find('/')==string::npos && documentation(path)) path.clear();
    return true;
}
static bool unpack(Batch& b,unzFile z,const Project& app,Progress& p,bool onlyPayload=false) {
    p.phase=Extracting;
    p.percent=0;
    unz_global_info64 meta{};
    if(unzGetGlobalInfo64(z,&meta)!=UNZ_OK||!meta.number_entry||meta.number_entry>384) return false;
    int code=unzGoToFirstFile(z);
    int entries=0;
    string prefix;
    bool started=false;
    while(code==UNZ_OK) {
        if(p.stop||++entries>384) return false;
        char name[256]={};
        unz_file_info64 info{};
        if(unzGetCurrentFileInfo64(z,&info,name,sizeof(name),nullptr,0,nullptr,0)!=UNZ_OK||
           info.size_filename>=sizeof(name)||strlen(name)!=info.size_filename||
           (info.flag&1)||((info.external_fa>>16)&0170000)==0120000) return false;
        string s=name;
        bool dir=s.ends_with("/");
        if(dir) {
            if(s.starts_with("./")) s.erase(0,2);
            if(!s.empty() && !safePath(s.substr(0,s.size()-1))) return false;
        } else if(!normalizeEntry(s,prefix,started)) {
            b.error="Unsafe or mixed ZIP paths";return false;
        }
        p.percent=int(100*(entries-1)/std::max<uint64_t>(1,meta.number_entry));
        if(!dir&&!s.empty()&&(!onlyPayload||s==payloadPath)&&!skip(app,s)) {
            if(info.uncompressed_size>1024*1024&&!spaceFor(info.uncompressed_size)) {
                b.error="Not enough SD space";return false;
            }
            // Count only entries from this archive. Hekate can already have
            // staged two of these files in the same transaction.
            unsigned bootPart=0;
            if(app.kind==Horizon) {
                if(s=="payload.bin") bootPart=1;
                else if(s=="bootloader/update.bin") bootPart=2;
                else if(s=="bootloader/sys/nyx.bin") bootPart=4;
                if(bootPart && (!info.uncompressed_size || (b.hocBootMask&bootPart))) return false;
                b.hocBootMask|=bootPart;
            }
            if(b.hocSharesBoot && (bootPart==2 || bootPart==4)) {
                auto i=std::find(b.files.begin(),b.files.end(),s);
                if(i==b.files.end()||remove((b.stage+s).c_str())!=0) return false;
                b.files.erase(i);
            }
            if(!allowed(app,s)) {b.error="Unsupported: "+leaf(s);return false;}
            // Keep the clean Hekate module available for X Delete while the
            // selected overclocked variant owns the active boot path.
            if(b.keepEmu && app.kind==Hekate && s==kipm) s=stockKipm;
            if(info.uncompressed_size>32*1024*1024||
               (b.total+=info.uncompressed_size)>80*1024*1024||!b.add(s)) return false;
            if(!budget::room(144*budget::KiB)){b.error=budget::low;return false;}
            if(unzOpenCurrentFile(z)!=UNZ_OK) return false;
            FILE* f=fopen((b.stage+s).c_str(),"wb");
            if(!f){b.error="Cannot write "+s;unzCloseCurrentFile(z);return false;}
            auto* buf=b.scratch.get(); int n=0; size_t wrote=0;
            while(!p.stop&&(n=unzReadCurrentFile(z,buf,unsigned(b.chunk)))>0) {
                if(wrote+size_t(n)>info.uncompressed_size||fwrite(buf,1,n,f)!=size_t(n)) {n=-1;break;}
                wrote+=n;
                if(info.uncompressed_size>=262144)
                    p.percent=int((100*(entries-1)+100*wrote/info.uncompressed_size)/meta.number_entry);
            }
            bool ok=fclose(f)==0;
            if(unzCloseCurrentFile(z)!=UNZ_OK||n<0||!ok||p.stop||wrote!=info.uncompressed_size) {
                b.error="ZIP read or SD write failed";return false;
            }
        }
        code=unzGoToNextFile(z);
    }
    return code==UNZ_END_OF_LIST_OF_FILE;
}
// Validate staged files before commit. Optional companion tools may move
// to their own releases. System modules and boot components are mandatory.
static string validatePackage(const Batch& b,const Project& app,const Release& release) {
    auto required=[&](std::initializer_list<const char*> names)->string {
        for(auto name:names) {
            struct stat st{};
            if(stat((b.stage+name).c_str(),&st) || !S_ISREG(st.st_mode) || st.st_size<=0)
                return "Missing or empty: "+leaf(name);
        }
        return {};
    };
    if(auto error=required({app.marker});!error.empty()) return error;
    if(app.kind==Emu) {
        if(auto error=required({kipm});!error.empty()) return error;
        string left,right;
        if(emuVersion(b.stage+app.marker,left)!=release.version || emuVersion(b.stage+kipm,right)!=release.version)
            return "emuMMC version mismatch";
        if(left!=variantName(release.file) || left!=right) return "emuMMC mode mismatch";
        return {};
    }
    const auto detected=detect(app,b.stage);
    if(detected.empty() || detected=="-") return "Unreadable version: "+leaf(app.marker);
    if(compare(detected,release.version)!=0) return "Expected "+release.version+", got "+detected;
    switch(app.kind) {
        case Self: {
            struct stat st{};
            if(stat((b.stage+bootFlag).c_str(),&st)||!S_ISREG(st.st_mode)) return "Missing boot2.flag";
            if(stat((b.stage+alertIcon).c_str(),&st)||st.st_size!=10000) return "Invalid notification icon";
            FILE* f=fopen((b.stage+bootModule).c_str(),"rb");
            if(!f) return "Missing boot checker";
            char magic[4];
            bool valid=fread(magic,1,4,f)==4 && !memcmp(magic,"PFS0",4);
            fclose(f);
            if(!valid) return "Invalid boot checker";
            return {};
        }
        case Atmos: return required({"atmosphere/stratosphere.romfs","atmosphere/hbl.nsp","bootloader/payloads/fusee.bin"});
        case Ultra: return required({payloadPath,"atmosphere/contents/420000000007E51A/exefs.nsp"});
        case Dock: return required({"atmosphere/contents/42000000000000A0/exefs.nsp"});
        case Fan: return required({"atmosphere/contents/00FF0000B378D640/exefs.nsp"});
        case Mission: return required({"atmosphere/contents/010000000000bd00/mitm.lst"});
        case Horizon:
            if(b.hocBootMask!=7 && (b.hocBootMask!=0 || compare(release.version,"2.7.0")<0))
                return "Incomplete Hocate boot set";
            return required({"atmosphere/exosphere.bin","atmosphere/kips/hoc.kip","atmosphere/contents/00FF0000636C6BFF/exefs.nsp"});
        case Hekate: return required({"bootloader/sys/nyx.bin","bootloader/sys/res.pak"});
        case Salty: return required({"SaltySD/saltynx_bootstrap.elf","atmosphere/contents/0000000000534C56/exefs.nsp"});
        case Overlay: return {};
        default: return "Unknown package type";
    }
}
static bool writeText(const string& path,const string& text) {
    FILE* f=fopen(path.c_str(),"wb");
    if(!f) return false;
    bool ok=fwrite(text.data(),1,text.size(),f)==text.size()&&fflush(f)==0;
    return fclose(f)==0 && ok;
}
// Copy an active original for recovery without ever renaming or writing it.
static bool backupActive(Batch& b,const string& name,Progress& p,bool stock=false) {
    struct stat st{};
    if(stat((root+name).c_str(),&st)!=0) return errno==ENOENT;
    const auto dst=stock?b.stage+stockKipm:b.old+name;
    if(st.st_size<=0||!spaceFor(st.st_size)||!parents(dst)) return false;
    FILE* src=fopen((root+name).c_str(),"rb");
    if(!src) return false;
    FILE* out=fopen(dst.c_str(),"wb");
    if(!out) {fclose(src);return false;}
    auto* buf=b.scratch.get(); size_t n,done=0;
    while(!p.stop&&(n=fread(buf,1,b.chunk,src))) {
        if(fwrite(buf,1,n,out)!=n) break;
        done+=n;
        p.percent=int(done*100/st.st_size);
    }
    bool ok=!ferror(src)&&done==size_t(st.st_size);
    fclose(src);
    ok=fclose(out)==0&&ok;
    if(ok&&!stock) b.deferred+="deferred "+name+"\n";
    return ok;
}
static string prepareAtmos(Batch& b,Progress& p) {
    if(amsStaged()) return "Finish the pending Atmosphere update";
    if(!exists(root+payloadPath)&&!exists(b.stage+payloadPath)) return "Install Ultrahand first";
    p.phase=Saving;
    // Done recognizes .ultra and launches the Ultrahand
    // updater outside the running OS. Never swap live package3 or romfs.
    for(const char* item:amsFiles) {
        string name=item;
        if(!backupActive(b,name,p)) return p.stop?"Canceled":"Backup failed: "+name;
        auto it=std::find(b.files.begin(),b.files.end(),name);
        if(it==b.files.end()||rename((b.stage+name).c_str(),(b.stage+name+".ultra").c_str()))
            return "Cannot stage "+name;
        *it+=".ultra";
    }
    return {};
}
static string commit(Batch& b,Progress& p) {
    // Same-volume renames. No replacement until the entire batch has been validated.
    b.scratch.reset();
    size_t bytes=b.deferred.size();
    for(const auto& name:b.files) bytes+=name.size()+5;
    if(!budget::room(160*budget::KiB+bytes)) return budget::low;
    string plan=b.deferred;
    plan.reserve(bytes);
    p.phase=Saving;
    p.percent=0;
    vector<bool> had;
    had.reserve(b.files.size());
    for(auto& s:b.files) {
        if(!parents(root+s)||!parents(b.old+s)) return "Cannot create folders";
        struct stat st{};
        bool present=stat((root+s).c_str(),&st)==0;
        if((!present&&errno!=ENOENT)||(present&&!S_ISREG(st.st_mode))) return "Invalid destination";
        if(present&&s.ends_with(".ultra")) return "Finish the pending Atmosphere update";
        if(p.stop) return "Canceled";
        had.push_back(present);
        p.percent=int(had.size()*100/b.files.size());
        plan+=(present?"old ":"new ")+s+"\n";
    }
    if(p.stop) return "Canceled";
    // No memory-based early exits once the journal is live. Keep enough
    // headroom for the UI, rollback, and error reporting.
    if(!budget::room(144*budget::KiB)) return budget::low;
    p.applying=true;
    p.phase=Applying;
    p.percent=0;
    auto journal=base()+"PENDING";
    if(!writeText(b.dir+"plan.txt",plan)||!writeText(journal,b.dir+"\n")) return "Cannot write recovery log";
    size_t done=0;
    bool recovered=true;
    string failedAt;
    auto recordError=[&](const char* op,const string& name) {
        int e=errno;
        string why=string(op)+" "+name+" errno="+std::to_string(e);
#ifdef __SWITCH__
        char result[24];
        snprintf(result,sizeof result," fs=0x%08x",unsigned(fsdevGetLastResult()));
        why+=result;
#endif
        failedAt=why;
    };
    for(auto& s:b.files) {
        if(had[done]&&rename((root+s).c_str(),(b.old+s).c_str())!=0) {
            recordError("backup",s);break;
        }
        if(rename((b.stage+s).c_str(),(root+s).c_str())!=0) {
            recordError("install",s);
            if(had[done]&&rename((b.old+s).c_str(),(root+s).c_str())) recovered=false;
            break;
        }
        done++;
        p.percent=int(done*100/b.files.size());
    }
    bool success=done==b.files.size();
    if(!success) {
        p.phase=Restoring;
        while(done) {
            auto& s=b.files[--done];
            if(remove((root+s).c_str())!=0) recovered=false;
            else if(had[done]&&rename((b.old+s).c_str(),(root+s).c_str())) recovered=false;
        }
    }
    b.committed=success;
    if(!success) writeText(base()+"last-error.txt",failedAt+"\n"+b.dir+"\n");
    if(!recovered||remove(journal.c_str())!=0) return "Check PENDING on the SD card";
    return success?"":"SD error. Changes reverted.";
}
bool validBatch(const Rows& rows,Mask m) {
    if(!m||(m>>N)) return false;
    for(int i=0;i<N;i++) if(m&bit(i)) {
        auto& r=rows[i];
        if(i==emuIndex && (variantName(r.release.file).empty() || !r.release.file.size)) return false;
        if(!r.eligible()||r.release.version.empty()||r.local!=detect(catalog[i],root)) return false;
    }
    return true;
}
string install(Rows& rows,Mask m,Progress& p,GetFile get) {
    if(pending()) return "Check PENDING on the SD card";
    if(!budget::room(256*budget::KiB+budget::work().io)) return budget::low;
    if(!validBatch(rows,m)) return "Check again";
    const bool activeAMS=(m&bit(0)) && (exists(root+amsFiles[0])||exists(root+amsFiles[1]));
    if((m&bit(0))&&amsStaged()) return "Finish the pending Atmosphere update";
    // A standalone Ultrahand installation may lack its update payload.
    // In that case extract just the helper, never an unselected launcher or module.
    bool needHelper=activeAMS&&!(m&bit(7))&&!exists(root+payloadPath);
    if(needHelper&&(rows[7].stale||!rows[7].release.file.size||rows[7].release.file.name!="sdout.zip"||
                    !rows[7].error.empty())) return "Check Ultrahand and retry";
    Batch b;
    if(!b.scratch) return budget::low;
    string prefix=base()+"backups/"+std::to_string((long long)time(nullptr))+"-";
    if(!parents(prefix)) return "Cannot open SD card";
    for(int k=0;k<1000;k++) {
        string d=prefix+std::to_string(k);
        if(mkdir(d.c_str(),0777)==0){b.dir=d+"/";break;}
        if(errno!=EEXIST) break;
    }
    if(b.dir.empty()) return "Cannot create backup folder";
    b.stage=b.dir+"stage/"; b.old=b.dir+"old/";
    b.keepEmu=(m&bit(emuIndex)) || ((m&bit(1)) && detect(catalog[emuIndex],root)!="-");
    bool copyOriginal=false;
    if((m&bit(emuIndex)) && !(m&bit(1)) && exists(root+kipm) &&
       (rows[emuIndex].local=="-" || !exists(root+stockKipm))) {
        string previous;
        copyOriginal=emuVersion(root+kipm,previous).empty() && previous.empty();
    }
    if(copyOriginal) {
        if(!b.add(stockKipm)||!backupActive(b,kipm,p,true)) return "Cannot stage emuMMC";
    }
    b.hocSharesBoot=(m&bit(1))&&(m&bit(2));
    for(int i=0;i<N;i++) if((m&bit(i))||(i==7&&needHelper)) {
        if(!budget::room(224*budget::KiB)) return budget::low;
        const bool onlyPayload=i==7&&needHelper;
        p.index=i;
        auto& app=catalog[i];
        auto& r=rows[i].release;
        auto download=[&](const Asset& a,const string& path)->string {
            if(p.stop) return "Canceled";
            if(!spaceFor(a.size)) return "Not enough SD space";
            p.phase=Downloading;
            p.percent=0;
            auto e=get(a,path,p);
            if(rows[i].cached && (e=="HTTP 404" || e=="Incomplete download" || e=="Unexpected asset size"))
                return "Cached release changed. Press +";
            if(!e.empty()) return e;
            p.phase=Verifying; p.percent=-1;
            return shaOK(path,a)?"":rows[i].cached?"SHA-256 mismatch. Press +":"SHA-256 mismatch";
        };
        bool ovl=app.kind==Overlay;
        if(ovl&&!b.add(app.marker)) return "Invalid destination";
        auto path=ovl?b.stage+app.marker:b.dir+"download.part";
        auto e=download(r.file,path);
        if(!e.empty()) return e;
        if(!ovl) {
            if(!budget::room(192*budget::KiB)) return budget::low;
            unzFile zip=unzOpen64(path.c_str());
            if(!zip) return "Invalid ZIP file";
            bool ok=unpack(b,zip,app,p,onlyPayload);
            if(unzClose(zip)!=UNZ_OK||!ok) return p.stop?"Canceled":!b.error.empty()?b.error:"Unsupported ZIP or SD full";
            remove(path.c_str());
        }
        if(app.kind==Atmos) {
            string fusee="bootloader/payloads/fusee.bin";
            if(!b.add(fusee)) return "Cannot stage fusee";
            e=download(r.fusee,b.stage+fusee);
            if(!e.empty()) return e;
        }
        if(onlyPayload) {
            if(!exists(b.stage+payloadPath)) return "Missing Ultrahand updater";
            continue;
        }
        auto validation=validatePackage(b,app,r);
        if(!validation.empty()) return validation;
    }
    if(p.stop) return "Canceled";
    if(copyOriginal || (b.keepEmu && (m&bit(1)))) {
        // Keep the stock module and digest in the same commit as the OC build.
        const string staged=b.stage+stockKipm;
        struct stat st{};
        if(stat(staged.c_str(),&st) || !S_ISREG(st.st_mode) || st.st_size<1024 || st.st_size>32*1024*1024)
            return "Missing Hekate module";
        auto digest=fileDigest(staged,st.st_size);
        if(digest.empty() || (copyOriginal && fileDigest(root+kipm,st.st_size)!=digest) ||
           !b.add(stockDigest) || !writeText(b.stage+stockDigest,digest))
            return "Cannot verify Hekate backup";
    }
    if(activeAMS) {
        p.index=0;
        auto err=prepareAtmos(b,p);
        if(!err.empty()) return err;
    }
    if(!validBatch(rows,m)||pending()) return "SD contents changed";
    auto err=commit(b,p);
    for(int i=0;i<N;i++) if((m&bit(i))||(i==1&&(m&bit(2)))) classify(rows[i],catalog[i]);
    return err;
}
}
