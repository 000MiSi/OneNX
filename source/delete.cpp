// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#include "menu.hpp"
#include "storage.hpp"
#include "sd.hpp"
#include <dirent.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#include <strings.h>
#include <algorithm>
#ifdef __SWITCH__
#include <switch.h>
#endif
namespace aio {
static constexpr auto ipl="bootloader/hekate_ipl.ini";
// Remove exact, active kip1 directives only. Keep comments, unrelated paths,
// line endings and whitespace in every surviving line byte-for-byte.
static bool stripHoc(const string& path,string& cleaned,bool& changed) {
    struct stat s{};
    if(stat(path.c_str(),&s)) return errno==ENOENT;
    auto text=loadText(path,32768);
    if(text.size()!=size_t(s.st_size)||text.find(char(0))!=string::npos) return false;
    for(size_t start=0;start<text.size();) {
        auto end=text.find('\n',start);
        if(end==string::npos) end=text.size();else ++end;
        string line=text.substr(start,end-start);
        auto comment=line.find_first_of(";#");
        if(comment!=string::npos) line.erase(comment);
        for(char& c:line) {
            if(c>='A'&&c<='Z') c+='a'-'A';
            if(c=='\\') c='/';
        }
        auto trim=[](string t) {
            t.erase(t.find_last_not_of(" \t\r\n")+1);
            t.erase(0,t.find_first_not_of(" \t\r\n"));
            return t;
        };
        auto eq=line.find('=');
        string value=eq==string::npos?"":trim(line.substr(eq+1));
        if(value.size()>1&&value.front()=='"'&&value.back()=='"') value=value.substr(1,value.size()-2);
        if(trim(line.substr(0,eq))=="kip1" && (value=="hoc.kip"||value.ends_with("/hoc.kip"))) {
            if(value!="atmosphere/kips/hoc.kip" && value!="/atmosphere/kips/hoc.kip" &&
               value!="sdmc:/atmosphere/kips/hoc.kip" && value!="hoc.kip") return false;
            changed=true;
        } else {
            if(value.find("/hoc.kip,")!=string::npos||value.find("/hoc.kip|")!=string::npos) return false;
            cleaned.append(text,start,end-start);
        }
        start=end;
    }
    return true;
}
static bool bootDependency() {
    string folder=root+"bootloader/ini/";
    auto d=opendir(folder.c_str());
    if(!d) return errno!=ENOENT;
    bool found=false;
    while(!found) {
        errno=0;
        auto e=readdir(d);
        if(!e) {found=errno!=0;break;}
        string name=e->d_name;
        if(name.size()>4 && !strcasecmp(name.c_str()+name.size()-4,".ini"))
        {
            string ignored;
            if(!stripHoc(folder+name,ignored,found)) found=true;
        }
    }
    closedir(d);
    return found;
}
static bool purge(const string& dir) {
#ifdef __SWITCH__
    auto fs=fsdevGetDeviceFileSystem("sdmc");
    return fs && R_SUCCEEDED(fsFsDeleteDirectoryRecursively(fs,dir.substr(5).c_str()));
#else
    auto d=opendir(dir.c_str());
    if(!d) return false;
    bool ok=true;
    while(auto e=readdir(d)) {
        if(!strcmp(e->d_name,".")||!strcmp(e->d_name,"..")) continue;
        string path=dir+"/"+e->d_name;
        struct stat st{};
        if(lstat(path.c_str(),&st) || !(S_ISDIR(st.st_mode)?purge(path):unlink(path.c_str())==0)) {ok=false;break;}
    }
    closedir(d);
    return ok && !rmdir(dir.c_str());
#endif
}
// Only fixed, private paths can enter the plan. No archives, manifests or
// community text files can contribute deletion targets.
string eraseProjects(Rows& rows,Mask m,Progress& p) {
    if(!m || m>>N || pending() || amsStaged()) return "Deletion blocked";
    std::vector<string> paths;
    string cleaned;
    bool edit=false,restore=false;
    for(int i=0;i<N;i++) if(m&bit(i)) {
        if(!removable(rows,i)||detect(catalog[i],root)!=rows[i].local) return "SD contents changed";
        p.index=i;
        if(i!=8) paths.emplace_back(catalog[i].marker);
        auto add=[&](std::initializer_list<const char*> names){for(auto n:names) paths.emplace_back(n);};
        switch(i) {
        case 2:
            if(bootDependency()||!stripHoc(root+ipl,cleaned,edit)) return "Check Hekate boot entries";
            if(edit) paths.insert(paths.begin(),ipl);
            add({"config/horizon-oc","atmosphere/kips/hoc.kip","atmosphere/contents/00FF0000636C6BFF",
                 "config/ultrahand/assets/notifications/hoc.rgba"});break;
        case 3:add({"SaltySD/saltynx_bootstrap.elf","SaltySD/saltynx_bootstrap32.elf","SaltySD/saltynx_core32.elf",
                    "SaltySD/exceptions.txt","SaltySD/flags/log.flag","atmosphere/contents/0000000000534C56",
                    "atmosphere/exefs_patches/SaltyNX_Fixes"});break;
        case 4:add({"SaltySD/plugins/FPSLocker"});break;
        case 5:add({"config/ReverseNX-RT","SaltySD/plugins/ReverseNX-RT"});break;
        case 6:add({"config/status-monitor"});break;
        case 8:add({"atmosphere/contents/010000000000bd00","config/MissionControl","atmosphere/exefs_patches/bluetooth_patches",
                    "atmosphere/exefs_patches/btm_patches","atmosphere/exefs_patches/hid_patches"});break;
        case 9:add({"config/NX-FanControl","atmosphere/contents/00FF0000B378D640"});break;
        case 10:add({"config/sys-modules"});break;
        case 11:add({"config/quickntp","config/quickntp.ini","switch/.overlays/quickntp.ini"});break;
        case 12:break; // Cheats and saves belong to the separate EdiZon app.
        case 13:add({"config/sys-dock","atmosphere/contents/42000000000000A0"});break;
        case emuIndex: {
            string build;
            const auto module=emuVersion(root+kipm,build);
            if(module=="-" || !version(module).empty() || !build.empty()) {
                struct stat st{};
                if(stat((root+stockKipm).c_str(),&st) || !S_ISREG(st.st_mode) || st.st_size<1024)
                    return "Reinstall Hekate before deleting";
                // Older OneNX backups predate the sidecar. Reject OC modules
                // even for legacy copies. Never replace a file on a hash error.
                string previous;
                if(st.st_size>32*1024*1024 || !emuVersion(root+stockKipm,previous).empty() || !previous.empty())
                    return "Invalid Hekate backup";
                struct stat hashStat{};
                if(!stat((root+stockDigest).c_str(),&hashStat)) {
                    const auto saved=loadText(root+stockDigest,64);
                    if(!S_ISREG(hashStat.st_mode) || saved.size()!=64 ||
                       fileDigest(root+stockKipm,st.st_size)!=saved) return "Invalid Hekate backup";
                } else if(errno!=ENOENT) return "Cannot read Hekate backup";
                restore=true;
                add({kipm,stockDigest});
            }
            add({"switch/sdbench.nro"});
            break;
        }
        default:return "Deletion blocked";
        }
    }
    std::vector<string> active;
    string plan="DELETE\n";
    for(auto& path:paths) {
        struct stat s{};
#ifndef __SWITCH__
        for(auto j=path.find('/');j!=string::npos;j=path.find('/',j+1))
            if(!lstat((root+path.substr(0,j)).c_str(),&s)&&S_ISLNK(s.st_mode)) return "Invalid destination";
        if(lstat((root+path).c_str(),&s)) {
#else
        if(stat((root+path).c_str(),&s)) {
#endif
            if(errno==ENOENT) continue;
            return "Cannot open SD card";
        }
        if(!S_ISREG(s.st_mode)&&!S_ISDIR(s.st_mode)) return "Invalid destination";
        plan+=std::to_string(active.size())+" "+path+"\n";
        active.push_back(path);
    }
    const auto temp=base()+"removing",journal=base()+"PENDING";
    makeDirs(base());
    if(p.stop) return "Canceled";
    if(active.empty()||mkdir(temp.c_str(),0777)) return "Deletion blocked";
    const string replacement=temp+"/clean.ini";
    if(edit && (!saveText(replacement,cleaned)||loadText(replacement,32768)!=cleaned)) {
        remove(replacement.c_str());rmdir(temp.c_str());return "SD card write failed";
    }
    if(restore) plan+="RESTORE "+string(stockKipm)+"\n";
    p.applying=true;
    if(!saveText(journal,plan)) {
        remove(replacement.c_str());rmdir(temp.c_str());return "Cannot write recovery log";
    }
    auto tmp=[&](size_t k){return temp+"/"+std::to_string(k);};
    bool published=false,restored=false,failed=false;
    size_t moved=0;
    for(auto& path:active) {
        if(rename((root+path).c_str(),tmp(moved).c_str())) {failed=true;break;}
        ++moved;
        if(edit && path==ipl) {
            if(rename(replacement.c_str(),(root+ipl).c_str())) {failed=true;break;}
            published=true;
        }
        if(restore && path==kipm) {
            if(rename((root+stockKipm).c_str(),(root+kipm).c_str())) {failed=true;break;}
            restored=true;
        }
    }
    // A previous manual removal may have left only the Atmosphere KIP.
    // Publish the saved module last when there was no active module to move.
    if(!failed && restore && !restored) {
        if(exists(root+kipm) || rename((root+stockKipm).c_str(),(root+kipm).c_str())) failed=true;
    }
    if(failed) {
        bool ok=true;
        while(moved) {
            auto k=--moved;
            if(published && active[k]==ipl && rename((root+ipl).c_str(),replacement.c_str())) ok=false;
            if(restored && active[k]==kipm && rename((root+kipm).c_str(),(root+stockKipm).c_str())) ok=false;
            if(rename(tmp(k).c_str(),(root+active[k]).c_str())) ok=false;
        }
        if(!ok||!purge(temp)||remove(journal.c_str())) return "Check PENDING on the SD card";
        return "SD error. Changes reverted.";
    }
    for(int i=0;i<N;i++) if(m&bit(i)) {
        classify(rows[i],catalog[i]);
        remove((root+"config/ultrahand/notifications/OneNX-"+std::to_string(i)+".notify").c_str());
    }
    if(!purge(temp)||remove(journal.c_str())) return "Check PENDING on the SD card";
    return {};
}
}
