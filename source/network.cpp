// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#include "aio.hpp"
#include <algorithm>
#include "quota.hpp"
#include "budget.hpp"
#include "storage.hpp"
#include <cerrno>
#include <unistd.h>
#ifdef __SWITCH__
#include <switch.h>
#endif
#include <curl/curl.h>
#include <cstdio>
#include <cstdlib>

namespace aio {
bool netStart() {
#ifdef __SWITCH__
    // Keep transfer memory small. libultrahand also mounts the SD for us.
    const auto& profile=budget::work();
    if(!budget::room(budget::network(profile)+320*budget::KiB)) return false;
    const SocketInitConfig cfg{
        .tcp_tx_buf_size=uint32_t(std::min<size_t>(profile.tx,16384)),.tcp_rx_buf_size=uint32_t(std::min<size_t>(profile.rx,32768)),
        .tcp_tx_buf_max_size=uint32_t(profile.tx),.tcp_rx_buf_max_size=uint32_t(profile.rx),
        .udp_tx_buf_size=512,.udp_rx_buf_size=512,
        .sb_efficiency=1,.bsd_service_type=BsdServiceType_User
    };
    if(R_FAILED(socketInitialize(&cfg))) return false;
#endif
    if(curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK) return true;
#ifdef __SWITCH__
    socketExit();
#endif
    return false;
}
void netStop() {
    curl_global_cleanup();
#ifdef __SWITCH__
    socketExit();
#endif
}
struct Transfer {
    Progress& progress;
    FILE* file;
    size_t limit, bytes=0;
    string text;
    Quota quota{};
    long long pause=0;
    bool tooLarge=false,prefixOnly=false;
};
static size_t receive(char* data,size_t n,size_t count,void* arg) {
    auto& t=*static_cast<Transfer*>(arg);
    size_t size=n*count;
    if(t.progress.stop) return 0;
    if(size>t.limit-t.bytes) {
        if(t.prefixOnly) t.text.append(data,t.limit-t.bytes);
        t.tooLarge=true;
        return 0;
    }
    if(t.file) {
        if(fwrite(data,1,size,t.file)!=size) return 0;
        t.progress.percent=int((t.bytes+size)*100/t.limit);
    } else t.text.append(data,size);
    t.bytes+=size;
    return size;
}
static int cancel(void* arg,curl_off_t,curl_off_t,curl_off_t,curl_off_t) {
    return static_cast<Progress*>(arg)->stop?1:0;
}
static size_t headers(char* data,size_t n,size_t count,void* arg) {
    static_cast<Transfer*>(arg)->quota.header(string(data,n*count));
    return n*count;
}
static string request(const string& url,Transfer& t) {
    if(!budget::room(224*budget::KiB+(t.file?0:t.limit))) return budget::low;
    if(!t.file) t.text.reserve(t.limit);
    CURL* h=curl_easy_init();
    if(!h) return "Out of memory";
    curl_easy_setopt(h,CURLOPT_URL,url.c_str());
    curl_easy_setopt(h,CURLOPT_BUFFERSIZE,long(budget::work().io));
    curl_easy_setopt(h,CURLOPT_USERAGENT,"OneNX/" APP_VERSION);
    curl_easy_setopt(h,CURLOPT_FOLLOWLOCATION,1L);
    curl_easy_setopt(h,CURLOPT_MAXREDIRS,5L);
#if LIBCURL_VERSION_NUM >= 0x075500
    curl_easy_setopt(h,CURLOPT_PROTOCOLS_STR,"https");
    curl_easy_setopt(h,CURLOPT_REDIR_PROTOCOLS_STR,"https");
#else
    curl_easy_setopt(h,CURLOPT_PROTOCOLS,long(CURLPROTO_HTTPS));
    curl_easy_setopt(h,CURLOPT_REDIR_PROTOCOLS,long(CURLPROTO_HTTPS));
#endif
#ifndef __SWITCH__
    if(auto ca=std::getenv("SSL_CERT_FILE")) curl_easy_setopt(h,CURLOPT_CAINFO,ca);
#endif
    curl_easy_setopt(h,CURLOPT_SSL_VERIFYPEER,1L);
    curl_easy_setopt(h,CURLOPT_SSL_VERIFYHOST,2L);
    curl_easy_setopt(h,CURLOPT_SSLVERSION,long(CURL_SSLVERSION_TLSv1_2));
    curl_easy_setopt(h,CURLOPT_NOSIGNAL,1L);
    curl_easy_setopt(h,CURLOPT_CONNECTTIMEOUT,10L);
    curl_easy_setopt(h,CURLOPT_TIMEOUT,t.prefixOnly?12L:t.file?180L:25L);
    curl_easy_setopt(h,CURLOPT_LOW_SPEED_LIMIT,64L);
    curl_easy_setopt(h,CURLOPT_LOW_SPEED_TIME,15L);
    curl_easy_setopt(h,CURLOPT_HEADERFUNCTION,headers);
    curl_easy_setopt(h,CURLOPT_HEADERDATA,&t);
    curl_easy_setopt(h,CURLOPT_WRITEFUNCTION,receive);
    curl_easy_setopt(h,CURLOPT_WRITEDATA,&t);
    curl_easy_setopt(h,CURLOPT_XFERINFOFUNCTION,cancel);
    curl_easy_setopt(h,CURLOPT_XFERINFODATA,&t.progress);
    curl_easy_setopt(h,CURLOPT_NOPROGRESS,0L);
    auto rc=curl_easy_perform(h);
    long http=0;
    curl_easy_getinfo(h,CURLINFO_RESPONSE_CODE,&http);
    curl_easy_cleanup(h);
    if(t.progress.stop) return "Canceled";
    t.pause=t.quota.delay(http,t.text,time(nullptr));
    if(http==403||http==429)
        return t.pause?waitMessage(t.pause):"GitHub denied access (403)";
    if(t.prefixOnly && t.tooLarge && http==200 && rc==CURLE_WRITE_ERROR) return {};
    if(t.tooLarge) return t.file?"Unexpected asset size":"Release metadata too large";
    if(rc==CURLE_OUT_OF_MEMORY) return budget::low;
    if(rc==CURLE_PEER_FAILED_VERIFICATION||rc==CURLE_SSL_CONNECT_ERROR) return "TLS error";
    if(rc!=CURLE_OK) return "Network error "+std::to_string(int(rc));
    if(http!=200) return "HTTP "+std::to_string(http);
    return {};
}
string fetch(const Asset& a,const string& path,Progress& p) {
    FILE* f=fopen(path.c_str(),"wb");
    if(!f) return "Cannot open SD card";
    Transfer t{p,f,a.size,0,{}};
    string e=request(a.url,t);
    if(fclose(f)!=0) return "SD card write failed";
    if(e.empty()&&t.bytes!=a.size) return "Incomplete download";
    return e;
}
// Each process owns its output files (including .part and quota deadlines).
// Either can read both slots. A crash or leftover 0.7.0 checking directory
// cannot hold a lock, and neither process can remove the other's output.
struct Slots {
    string own,other;
    explicit Slots(CheckMode mode) {
        own=base()+"cache/";
        other=own+"boot/";
        if(mode==CheckMode::Boot) std::swap(own,other);
        makeDirs(own);
    }
    long long retryIn() const {
        long long wait=0,now=time(nullptr);
        for(auto dir:{&own,&other}) {
            auto until=atoll(loadText(*dir+"resume",32).c_str());
            if(until>now && until<=now+86400) wait=std::max(wait,until-now);
        }
        return wait;
    }
};
static string github(const Project& app,Progress& p,string& body,long long& pause) {
    Transfer t{p,nullptr,budget::work().json,0,{}};
    string err=request(string("https://api.github.com/repos/")+app.repo+"/releases/latest",t);
    body=std::move(t.text);
    pause=t.pause;
    return err;
}
static bool readRelease(const string& path,const Project& app,Release& out,long long& age) {
    auto data=loadText(path,budget::work().json+32);
    auto sep=data.find('\n');
    if(sep==string::npos || sep>15) return false;
    auto stamp=atoll(data.c_str());
    if(stamp<=0 || stamp>time(nullptr)) return false;
    const auto elapsed=time(nullptr)-stamp;
    if(elapsed<0 || elapsed>7*86400 || elapsed>=age) return false;
    data.erase(0,sep+1);
    Release candidate;
    if(!parse(app,data,candidate)) return false;
    out=std::move(candidate);
    age=elapsed;
    return true;
}
string check(Rows& rows,Progress& p,CheckMode mode,MetadataRequest get,int only,RowReady ready) {
    if(!get) get=github;
    Slots slots(mode);
    const int ttl=mode==CheckMode::Manual?1200:3600;
    string blocked,warning;
    bool writeFailed=false;
    for(int step=0;step<N;step++) {
        if(p.stop) return "Canceled";
        if(!budget::room(224*budget::KiB+budget::work().json*2)) return budget::low;
        // Approach from opposite ends to share results when both checks run.
        const int i=mode==CheckMode::Boot?N-1-step:step;
        if(mode==CheckMode::Single && i!=only) continue;
        p.index=i;
        auto& r=rows[i];
        r=Row{};
        const Project& app=catalog[i];
        if(mode==CheckMode::Boot && detect(app,root)=="-") {
            if(ready) ready(rows,i);
            continue;
        }
        const string name=string(app.id)+".json";
        Release previous;
        long long age=7*86400+1;
        readRelease(slots.own+name,app,previous,age);
        readRelease(slots.other+name,app,previous,age);
        bool have=!previous.version.empty();
        if(mode!=CheckMode::Single && have && age<ttl) {
            r.release=std::move(previous);
            r.cached=true;
        } else {
            if(blocked.empty()) {
                auto wait=slots.retryIn();
                if(wait) blocked=waitMessage(wait);
            }
            r.error=blocked;
            if(r.error.empty()) {
                long long pause=0;
                string body;
                r.error=get(app,p,body,pause);
                if(app.kind==Self && r.error=="HTTP 404" && !have) {
                    r.error="No release";
                    classify(r,app);
                    if(ready) ready(rows,i);
                    continue;
                }
                if(p.stop) return "Canceled";
                if(r.error==budget::low) return r.error;
                if(pause>0) {
                    if(!saveText(slots.own+"resume",std::to_string(time(nullptr)+pause))) writeFailed=true;
                    blocked=waitMessage(pause);
                }
                if(r.error.empty()) {
                    if(parse(app,body,r.release)) {
                        body.insert(0,std::to_string(time(nullptr))+"\n");
                        if(!saveText(slots.own+name,body)) writeFailed=true;
                    } else r.error="Unsupported release";
                }
                if(r.error=="Network error 6" || r.error=="Network error 7" ||
                   r.error=="Network error 28" || r.error=="TLS error") blocked=r.error;
            }
            if(!r.error.empty()) {
                if(warning.empty()) warning=r.error;
                if(have && r.error!="Unsupported release") {
                    r.release=std::move(previous);
                    r.cached=r.stale=true;
                }
            }
        }
        classify(r,app);
        if(ready) ready(rows,i);
    }
    if(!warning.empty()) return blocked.empty()?warning:blocked;
    return writeFailed?"SD cache write failed":"";
}
string checkReport(const Rows& rows,const string& result,unsigned configured,bool boot) {
    string report="OneNX " APP_VERSION " "+std::to_string(time(nullptr))+"\n";
    report+="Overlay Memory: "+std::to_string(configured)+" MB\n";
    if(boot) {
        report+="Boot heap: 768 KiB (independent)\n";
        report+="Boot socket buffers: "+std::to_string(budget::network(budget::work())/budget::KiB)+" KiB\n";
    } else {
        report+="Overlay profile: "+std::to_string(budget::ui().mb)+" MB\n";
        report+="Transfer profile: "+std::to_string(budget::work().mb)+" MB\n";
    }
    report+=result.empty()?"Check complete\n":result+"\n";
    for(int i=0;i<N;i++) {
        const auto& r=rows[i];
        if(r.state==Waiting) continue;
        report+=string(catalog[i].title)+" "+versionPair(r)+" ";
        report+=r.stale?"stale":r.cached?"cache":r.error.empty()?"online":"failed";
        if(!r.error.empty()) report+=" - "+r.error;
        report+="\n";
    }
    return report;
}
}

namespace aio {
string localHos() {
#ifdef __SWITCH__
    auto v=hosversionGet();
    if(v) return std::to_string(HOSVER_MAJOR(v))+"."+std::to_string(HOSVER_MINOR(v))+"."+std::to_string(HOSVER_MICRO(v));
#endif
    return {};
}
static bool hosNumber(const string& s) {
    return !s.empty() && s.size()<=11 && s.find_first_not_of("0123456789.")==string::npos
        && std::count(s.begin(),s.end(),'.')==2 && version(s)==s;
}
// Nintendo lists Switch releases in reverse chronological order. Ignore scripts,
// page build numbers and arbitrary version strings outside the release heading.
string parseHos(const string& html) {
    constexpr std::string_view current=R"(name="current">Ver. )";
    auto start=html.find(current);
    if(start!=string::npos) {
        start+=current.size();
        auto end=html.find(" (Released ",start);
        if(end==string::npos || end-start>11) return {};
        auto number=html.substr(start,end-start);
        return hosNumber(number)?number:"";
    }
    auto title=html.find("更新内容</h2>");
    if(title==string::npos) return {};
    auto h=html.find("<h3",title);
    if(h==string::npos || (h=html.find('>',h))==string::npos) return {};
    auto end=html.find("（",++h);
    if(end==string::npos||end-h>11) return {};
    auto number=html.substr(h,end-h);
    return hosNumber(number)?number:"";
}
void checkHos(Hos& hos,Progress& p,CheckMode mode) {
    hos.latest.clear();
    hos.cached=false;
    hos.source.clear();
    if(p.stop || hos.local.empty()) return;
    Slots slots(mode);
    const auto now=time(nullptr);
    long long newest=0;
    for(auto dir:{&slots.own,&slots.other}) {
        auto data=loadText(*dir+"hos.txt",48);
        auto pos=data.find('\n');
        if(pos==string::npos) continue;
        const auto stamp=atoll(data.c_str());
        if(stamp>newest && stamp<=now && now-stamp<3600 && hosNumber(data.substr(pos+1))) {
            hos.latest=data.substr(pos+1);
            newest=stamp;
            hos.cached=true;
        }
    }
    if(hos.cached && mode!=CheckMode::Single) {hos.source="cache";return;}
    if(hos.cached) hos.source="cache";
    // HOS is never a catalog item. Read only the release tag. Do not select
    // an asset, write a release document to the SD or follow a download URL.
    auto publish=[&](const string& value,const char* source) {
        hos.cached=false;
        hos.latest=value;
        hos.source=source;
        if(!saveText(slots.own+"hos.txt",std::to_string(now)+"\n"+value))
            hos.source+=" (cache write failed)";
    };
    if(!slots.retryIn()) {
        Transfer t{p,nullptr,16384,0,{}};
        auto err=request("https://api.github.com/repos/THZoria/NX_Firmware/releases/latest",t);
        if(p.stop || err==budget::low) return;
        if(t.pause>0) saveText(slots.own+"resume",std::to_string(time(nullptr)+t.pause));
        if(err.empty()) {
            auto tag=stableTag(t.text);
            if(hosNumber(tag)) {publish(tag,"GitHub release tag");return;}
            err="Invalid HOS tag";
        }
        hos.source=err;
    } else hos.source="GitHub quota pause";
    for(auto url:{"https://en-americas-support.nintendo.com/app/answers/detail/a_id/22525/",
                  "https://support.nintendo.com/jp/switch/system_update/index.html"}) {
        Transfer t{p,nullptr,32768,0,{}};
        t.prefixOnly=true;
        const string err=request(url,t);
        if(p.stop||err==budget::low) return;
        auto number=err.empty()?parseHos(t.text):string{};
        if(!number.empty()) {publish(number,"Nintendo Support");return;}
        hos.source+=" / "+(err.empty()?"Unexpected page":err);
    }
}
}

#include "games.hpp"
namespace aio {
string refreshGames(Progress& p) {
    makeDirs(base());
    const string path=base()+"versions.txt",tmp=path+".part";
    FILE* f=fopen(tmp.c_str(),"wb");
    if(!f) return "SD write failed";
    Transfer t{p,f,4*1024*1024,0,{}};
    string err=request("https://raw.githubusercontent.com/16BitWonder/nx-versions/master/versions.txt",t);
    if(fclose(f)) err="SD write failed";
    if(err.empty()) {
        f=fopen(tmp.c_str(),"rb");
        if(!matchGames(f,nullptr,0,p)) err="Invalid version list";
        if(f) fclose(f);
    }
    if(err.empty() && !p.stop) {
        const string old=path+".old";
        remove(old.c_str());
        bool saved=rename(path.c_str(),old.c_str())==0;
        if(rename(tmp.c_str(),path.c_str())==0) {remove(old.c_str());return {};}
        if(saved) rename(old.c_str(),path.c_str());
        err="Cannot save version list";
    }
    remove(tmp.c_str());
    return p.stop?"Canceled":err;
}
}
