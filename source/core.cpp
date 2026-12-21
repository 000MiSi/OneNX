// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#include "aio.hpp"
#include "budget.hpp"
#include <cJSON.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>
#include <sys/stat.h>
#include <cerrno>

namespace aio {
string root="sdmc:/";
static bool digit(char c) { return c>='0' && c<='9'; }
using Order=std::array<int,5>;
// Only support unambiguous numeric releases and the +rN revisions of Status Monitor.
static bool split(const string& s,Order& out) {
    size_t i=0;
    for(int k=0;k<5;k++) {
        if(i>=s.size() || !digit(s[i])) return false;
        int n=0;
        while(i<s.size() && digit(s[i])) {
            if(n>99999) return false;
            n=n*10+s[i++]-'0';
        }
        out[k]=n;
        if(i==s.size()) return k>=1;
        if(k<3 && s[i]=='.') {i++;continue;}
        if(k>=1 && k<4 && s.compare(i,2,"+r")==0) {i+=2;k=3;continue;}
        return false;
    }
    return false;
}
string version(string s) {
    while(!s.empty() && s.back()==' ') s.pop_back();
    if(!s.empty() && (s[0]=='v'||s[0]=='V')) s.erase(0,1);
    Order v{};
    return split(s,v)?s:"";
}
int compare(const string& a,const string& b) {
    Order x{},y{};
    if(!split(a,x)||!split(b,y)) return 2;
    return x==y?0:x<y?-1:1;
}

struct Close { void operator()(FILE* f) const { fclose(f); } };
using File=std::unique_ptr<FILE,Close>;
static bool at(FILE* f,long pos,void* buf,size_t n) {
    return fseek(f,pos,SEEK_SET)==0 && fread(buf,1,n,f)==n;
}
static string nacp(FILE* f,const Project& p) {
    char m[4],v[17]={}; uint32_t size=0; uint64_t off=0,len=0;
    if(!at(f,16,m,4)||memcmp(m,"NRO0",4)||!at(f,24,&size,4)||size>32*1024*1024||
       !at(f,size,m,4)||memcmp(m,"ASET",4)||!at(f,size+24,&off,8)||
       !at(f,size+32,&len,8)||len<0x3070||off>16*1024*1024||
       !at(f,size+off+0x3060,v,16)) return {};
    if(p.kind==Self) {
        char title[6]={};
        if(!at(f,size+off,title,6)||memcmp(title,"OneNX",6)) return {};
    }
    if(!strcmp(p.id,"ultra")) {
        char title[11]={};
        if(!at(f,size+off,title,10)||strncmp(title,"Ultrahand",9)) return {};
    }
    if(!strcmp(p.id,"edizon")) {
        // Release NACPs carry a seven-digit commit suffix, e.g. v1.0.15-a12ce33.
        string tag(v);
        size_t dash=tag.find('-');
        if(dash!=string::npos && tag.size()==dash+8 &&
           tag.find_first_not_of("0123456789abcdefABCDEF",dash+1)==string::npos)
            return version(tag.substr(0,dash));
    }
    return version(v);
}
// MissionControl embeds its release build name in the module's executable.
// Bound the scan and retain overlap for a build name crossing a read boundary.
static string missionVersion(FILE* f) {
    char buf[4096];
    if(!at(f,0,buf,4)||memcmp(buf,"PFS0",4)) return {};
    string chunk;
    for(int k=0;k<1024;k++) {
        size_t n=fread(buf,1,sizeof buf,f);
        if(!n) break;
        chunk.append(buf,n);
        for(size_t pos=0;(pos=chunk.find("-master-",pos))!=string::npos;pos++) {
            size_t start=pos;
            while(start>0 && (digit(chunk[start-1])||chunk[start-1]=='.')) --start;
            if(start==pos || pos+15>chunk.size()) continue;
            string v=version(chunk.substr(start,pos-start));
            if(!v.empty() && std::count(v.begin(),v.end(),'.')==2 &&
                chunk.substr(pos+8,7).find_first_not_of("0123456789abcdef")==string::npos)
                return v;
        }
        if(chunk.size()>64) chunk.erase(0,chunk.size()-64);
    }
    return {};
}
string variantName(const Asset& asset) {
    for(auto name:builds) if(asset.name.ends_with(string("-")+name+".zip")) return name;
    return {};
}
bool chooseBuild(Release& r,const string& name) {
    for(auto& a:r.choices) if(!name.empty() && variantName(a)==name) {r.file=a;return true;}
    return false;
}
// Both upstream modules contain the same version and memory mode banner.
// Stock Hekate has a kipm too, so filenames alone cannot identify the fork.
string emuVersion(const string& path,string& build) {
    File file(fopen(path.c_str(),"rb"));
    if(!file) return errno==ENOENT?"-":"";
    char block[4096];
    string text;
    constexpr std::string_view prefix="emummc-overclocking v";
    for(int k=0;k<256;k++) {
        size_t n=fread(block,1,sizeof block,file.get());
        if(!n) break;
        text.append(block,n);
        auto pos=text.find(prefix);
        if(pos!=string::npos) {
            pos+=prefix.size();
            auto split=text.find(' ',pos),end=text.find(char(0),pos);
            if(split<end && end!=string::npos && end-pos<=40) {
                build=text.substr(split+1,end-split-1);
                for(auto name:builds) if(build==name) return version(text.substr(pos,split-pos));
                return {};
            }
        }
        if(text.size()>80) text.erase(0,text.size()-80);
    }
    return {};
}
string detect(const Project& p,const string& sd) {
    if(p.kind==Emu) {
        string left,right;
        string a=emuVersion(sd+p.marker,left),b=emuVersion(sd+kipm,right);
        if(a=="-" && b=="") return "-";
        if(a=="-" && !right.empty()) return b;
        if(!left.empty() && (right.empty() || (a==b && left==right))) return a;
        return a=="-" && b=="-"?"-":"";
    }
    File file(fopen((sd+p.marker).c_str(),"rb"));
    if(!file) return errno==ENOENT?"-":"";
    FILE* f=file.get();
    unsigned char b[64];
    if(p.kind==Atmos) {
        if(!at(f,0,b,64)||memcmp(b,"PK31",4)||memcmp(b+32,"FSS0",4)||!b[59]) return {};
        return std::to_string(b[59])+"."+std::to_string(b[58])+"."+std::to_string(b[57]);
    }
    if(p.kind==Hekate) {
        if(!at(f,0x118,b,8)||memcmp(b,"ICTC",4)||!digit(b[4])||!digit(b[5])||!digit(b[6])) return {};
        return string(1,b[4])+"."+char(b[5])+"."+char(b[6]);
    }
    if(p.kind==Mission) return missionVersion(f);
    if(p.kind==Salty) {
        char buf[4096]; string chunk;
        for(int k=0;k<512;k++) {
            size_t n=fread(buf,1,sizeof buf,f);
            if(!n) break;
            chunk.append(buf,n);
            auto pos=chunk.find("SaltyNX Core ");
            while(pos!=string::npos) {
                pos+=13;
                auto end=chunk.find(':',pos);
                if(end!=string::npos && end-pos<=24) {
                    auto v=version(chunk.substr(pos,end-pos));
                    if(!v.empty()) return v;
                }
                pos=chunk.find("SaltyNX Core ",pos);
            }
            if(chunk.size()>64) chunk.erase(0,chunk.size()-64);
        }
        return {};
    }
    return nacp(f,p);
}
void classify(Row& r,const Project& p) {
    r.local=detect(p,root);
    if(p.kind==Emu) {
        r.variant.clear();
        if(r.local!="-" && !r.local.empty()) {
            emuVersion(root+p.marker,r.variant);
            if(r.variant.empty()) emuVersion(root+kipm,r.variant);
        }
        r.release.file={};
        chooseBuild(r.release,r.variant);
    }
    if(p.kind==Atmos&&amsStaged()) r.state=Staged;
    else if((!r.error.empty()&&!r.stale)||r.release.version.empty()) r.state=Failed;
    else if(r.local=="-") r.state=Missing;
    else if(r.local.empty()) r.state=Unknown;
    else {
        int c=compare(r.local,r.release.version);
        r.state=c==0?Current:c<0?Newer:c==1?Ahead:Unknown;
        // A fork can have the same NACP version. Only offer manual replacement,
        // never announce it as a new release or include it in the automatic batch.
        if(r.state==Current && !strcmp(p.id,"monitor") && !shaOK(root+p.marker,r.release.file))
            r.state=Different;
    }
}
Mask matches(const Rows& rows,State state) {
    Mask result=0;
    for(int i=0;i<N;i++) if(rows[i].state==state) result|=bit(i);
    return result;
}
Mask selectedMask(const Rows& rows,Mask selection) {
    Mask result=0;
    for(int i=0;i<N;i++) {
        const auto& row=rows[i];
        if((selection&bit(i)) && row.eligible())
            result|=bit(i);
    }
    return result;
}
string versionPair(const Row& r) {
    if(r.state==Waiting) return "...";
    if(r.state==Staged) return tr("Restart needed");
    string installed=r.local.empty()?"?":r.local;
    string latest=r.error=="No release"?"N/A":r.state==Failed?tr("Error"):r.release.version;
    return installed+" / "+latest+((r.cached||r.stale)&&!r.release.version.empty()?"*":"");
}
Mask updates(const Rows& rows) {
    Mask result=0;
    for(int i=0;i<N;i++) {
        const auto& r=rows[i];
        if((i!=emuIndex || r.release.file.size) && !r.stale && r.state==Newer && !r.local.empty() && r.local!="-" &&
           compare(r.local,r.release.version)==-1) result|=bit(i);
    }
    return result;
}
// Recheck the SD before notifying in case a project disappeared during the scan.
Mask notificationUpdates(const Rows& rows,int only) {
    Mask mask=updates(rows);
    if(only>=0) mask=only<N ? mask&bit(only) : 0;
    for(int i=0;i<N;i++) if(mask&bit(i)) {
        const auto local=detect(catalog[i],root);
        if(local.empty() || local=="-" || compare(local,rows[i].release.version)!=-1)
            mask&=~bit(i);
    }
    return mask;
}
string notice(const Rows& rows,int i) {
    if(i==selfIndex) return "OneNX "+rows[i].release.version+" available. Update from Options";
    return string(catalog[i].title)+" "+rows[i].release.version+" "+tr("available");
}
string confirmLabel(const Rows& rows,Mask mask) {
    return (mask&matches(rows,Missing))?"Install":"Reinstall";
}
static string field(cJSON* obj,const char* key) {
    auto item=cJSON_GetObjectItemCaseSensitive(obj,key);
    return cJSON_IsString(item)?item->valuestring:"";
}
static bool assetMatches(const Project& p,const string& n,const string& v) {
    if(p.kind==Emu) {
        for(auto name:builds) if(n=="v"+v+"-"+name+".zip") return true;
        return false;
    }
    if(p.kind==Self) return n=="OneNX-v"+v+"-SD.zip";
    if(p.kind==Mission) return n.starts_with("MissionControl-"+v+"-")&&n.ends_with(".zip")&&n.find("debug")==string::npos;
    if(p.kind==Atmos) return n.starts_with("atmosphere-"+v+"-") && n.ends_with(".zip") && n.find("debug")==string::npos;
    if(p.kind==Hekate) return n.starts_with("hekate_ctcaer_"+v+"_Nyx_") && n.ends_with(".zip");
    return n==p.asset;
}
using Json=std::unique_ptr<cJSON,decltype(&cJSON_Delete)>;
static Json stableRelease(const string& json) {
    Json doc(nullptr,cJSON_Delete);
    // A compact array can otherwise expand to thousands of cJSON allocations.
    // Count structural delimiters only outside quoted strings.
    if(json.size()>budget::work().json) return Json(nullptr,cJSON_Delete);
    size_t tokens=0;
    bool quoted=false,escaped=false;
    for(char ch:json) {
        if(escaped){escaped=false;continue;}
        if(quoted && ch=='\\'){escaped=true;continue;}
        if(ch=='"'){quoted=!quoted;continue;}
        if(!quoted && (ch=='{'||ch=='['||ch==','||ch==':') && ++tokens>1536)
            return Json(nullptr,cJSON_Delete);
    }
    if(!budget::room(128*budget::KiB+tokens*112+json.size())) return Json(nullptr,cJSON_Delete);
    if(json.find(char(0))!=string::npos) return doc;
    doc.reset(cJSON_ParseWithOpts(json.c_str(),nullptr,true));
    auto j=doc.get();
    if(!j||!cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(j,"draft"))||
       !cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(j,"prerelease"))) return Json(nullptr,cJSON_Delete);
    return doc;
}
string stableTag(const string& json) {
    auto doc=stableRelease(json);
    return doc?version(field(doc.get(),"tag_name")):"";
}
bool parse(const Project& p,const string& json,Release& out) {
    auto doc=stableRelease(json);
    auto j=doc.get();
    if(!j) return false;
    Release r;
    r.version=version(field(j,"tag_name"));
    auto files=cJSON_GetObjectItemCaseSensitive(j,"assets");
    if(r.version.empty()||!cJSON_IsArray(files)) return false;
    cJSON* a;
    cJSON_ArrayForEach(a,files) {
        string name=field(a,"name");
        bool fusee=p.kind==Atmos && name=="fusee.bin";
        if(!fusee && !assetMatches(p,name,r.version)) continue;
        if(p.kind==Emu) {
            for(auto& prev:r.choices) if(prev.name==name) return false;
            r.choices.emplace_back();
        }
        Asset& dst=p.kind==Emu?r.choices.back():fusee?r.fusee:r.file;
        string digest=field(a,"digest"),url=field(a,"browser_download_url");
        auto sz=cJSON_GetObjectItemCaseSensitive(a,"size");
        if(dst.size || !cJSON_IsNumber(sz) || sz->valuedouble<=0 || sz->valuedouble>32*1024*1024 ||
           !url.starts_with(string("https://github.com/")+p.repo+"/releases/download/") ||
           url.size()>1000 || !digest.starts_with("sha256:") || digest.size()!=71 ||
           digest.find_first_not_of("0123456789abcdef",7)!=string::npos) return false;
        dst={name,url,digest.substr(7),size_t(sz->valuedouble)};
    }
    if(p.kind==Emu ? r.choices.empty() : (!r.file.size || (p.kind==Atmos&&!r.fusee.size))) return false;
    out=std::move(r);
    return true;
}
}
