// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#pragma once
#include "storage.hpp"
#include <cerrno>
#include <cstdlib>

namespace aio {
struct Options {
    bool boot=true, notifications=true, hos=true;
    int delay=15, duration=3;
    int milliseconds() const {return duration*1000;}
    void step(bool startup,int direction) {
        int& seconds=startup?delay:duration;
        int unit=startup?5:1,limit=startup?60:10;
        seconds+=unit*direction;
        if(seconds>limit) seconds=unit;
        if(seconds<unit) seconds=limit;
    }
    string encode() const {
        return "[OneNX]\nboot_check="+std::to_string(boot)+"\nboot_delay="+std::to_string(delay)+
            "\nnotifications="+std::to_string(notifications)+"\nhos_check="+std::to_string(hos)+
            "\nnotification_seconds="+std::to_string(duration)+"\n";
    }
    static Options parse(const string& text) {
        Options o;
        for(size_t start=0;start<text.size();) {
            auto end=text.find_first_of("\r\n",start);
            string line=text.substr(start,end-start);
            start=end==string::npos?text.size():end+1;
            auto eq=line.find('=');
            if(eq==string::npos) continue;
            auto key=line.substr(0,eq),value=line.substr(eq+1);
            if(value.empty()||value.size()>2||value.find_first_not_of("0123456789")!=string::npos) continue;
            int n=atoi(value.c_str());
            if(key=="boot_check" && n<=1) o.boot=n;
            if(key=="notifications" && n<=1) o.notifications=n;
            if(key=="hos_check" && n<=1) o.hos=n;
            if(key=="boot_delay" && n>=5 && n<=60 && n%5==0) o.delay=n;
            if(key=="notification_seconds" && n>=1 && n<=10) o.duration=n;
        }
        return o;
    }
};
inline Options readOptions() {
    auto path=base()+"options.ini";
    auto data=loadText(path,1024);
    if(data.empty()) data=loadText(path+".old",1024);
    return Options::parse(data);
}
inline bool saveOptions(const Options& o) {
    makeDirs(base());
    auto file=base()+"options.ini",tmp=file+".new",old=file+".old";
    if(!saveText(tmp,o.encode()) || loadText(tmp,1024)!=o.encode()) return false;
    struct stat s{};
    bool had=stat(file.c_str(),&s)==0;
    if(had) {
        if(!S_ISREG(s.st_mode)) return false;
        remove(old.c_str());
        if(rename(file.c_str(),old.c_str())) return false;
    } else if(errno!=ENOENT) return false;
    if(rename(tmp.c_str(),file.c_str())) {
        if(had) rename(old.c_str(),file.c_str());
        return false;
    }
    remove(old.c_str());
    return true;
}
inline void clearDisabledAlerts(const Options& o) {
    const auto dir=root+"config/ultrahand/notifications/OneNX-";
    if(!o.boot || !o.notifications || !o.hos) remove((dir+"HOS.notify").c_str());
    if(!o.boot || !o.notifications)
        for(int i=0;i<N;i++) remove((dir+std::to_string(i)+".notify").c_str());
}
}
