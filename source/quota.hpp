// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#pragma once
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <string>
#include <strings.h>
namespace aio {
struct Quota {
    long long retry=0, reset=0;
    bool empty=false;
    void header(const std::string& line) {
        if(line.starts_with("HTTP/")) {*this={};return;}
        if(!strncasecmp(line.c_str(),"retry-after:",12)) retry=atoll(line.c_str()+12);
        if(!strncasecmp(line.c_str(),"x-ratelimit-reset:",18)) reset=atoll(line.c_str()+18);
        if(!strncasecmp(line.c_str(),"x-ratelimit-remaining:",22))
            empty=line.find_first_not_of(" \t",22)!=std::string::npos && atoi(line.c_str()+22)==0;
    }
    long long delay(long http,const std::string& body,long long now) const {
        if(http!=403 && http!=429 && http!=200) return 0;
        if(!empty && retry<=0 && http!=429 &&
           !(http==403 && body.find("rate limit")!=std::string::npos)) return 0;
        long long d=std::max(retry,empty&&reset>now?reset-now:0LL);
        return d>0?std::min(d,86400LL):300;
    }
};
inline std::string waitMessage(long long seconds) {
    return "GitHub limit - retry in "+std::to_string(std::max(1LL,(seconds+59)/60))+" min";
}
}
