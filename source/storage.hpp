// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#pragma once
#include "aio.hpp"
#include <cstdio>
#include <sys/stat.h>
namespace aio {
inline void makeDirs(const string& path) {
    for(auto i=root.size();(i=path.find('/',i))!=string::npos;i++)
        mkdir(path.substr(0,i).c_str(),0777);
}
inline bool saveText(const string& path,const string& data) {
    string tmp=path+".part";
    FILE* f=fopen(tmp.c_str(),"wb");
    if(!f) return false;
    bool ok=fwrite(data.data(),1,data.size(),f)==data.size();
    ok=fclose(f)==0&&ok;
    if(ok) {
        // libnx cannot rename over an existing SD file. Only replace disposable metadata.
        remove(path.c_str());
        if(rename(tmp.c_str(),path.c_str())==0) return true;
    }
    remove(tmp.c_str());
    return false;
}
inline string loadText(const string& path,size_t limit) {
    FILE* f=fopen(path.c_str(),"rb");
    if(!f) return {};
    string result;
    if(!fseek(f,0,SEEK_END)) {
        long size=ftell(f);
        if(size>0 && size_t(size)<=limit && !fseek(f,0,SEEK_SET)) {
            result.resize(size);
            if(fread(result.data(),1,size,f)!=size_t(size)) result.clear();
        }
    }
    fclose(f);
    return result;
}
}
