// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#include "sd.hpp"
#include "storage.hpp"
#include <cstdio>
#include <cstring>
#ifdef __SWITCH__
#include <switch.h>
#else
#include <openssl/sha.h>
#endif
namespace aio {
// nx-ovlloader stores the size in bytes as a little-endian u64. Read only.
// The sysmodule reports this value but never borrows the overlay's heap.
unsigned configuredMB(unsigned fallback) {
    auto raw=loadText(root+"config/nx-ovlloader/heap_size.bin",sizeof(uint64_t));
    if(raw.size()==sizeof(uint64_t)) {
        uint64_t value=0;
        memcpy(&value,raw.data(),sizeof(value));
        for(unsigned mb:{4u,6u,8u,10u}) if(value==uint64_t(mb)*1048576) return mb;
    }
    return fallback;
}
bool pending(){return exists(base()+"PENDING") || exists(root+"config/switch-aio/PENDING");}
bool amsStaged(){
    return exists(root+amsFiles[0]+".ultra")||exists(root+amsFiles[1]+".ultra");
}
string fileDigest(const string& path,size_t expected) {
    FILE* f=fopen(path.c_str(),"rb");
    if(!f) return {};
#ifdef __SWITCH__
    Sha256Context ctx;
    sha256ContextCreate(&ctx);
#else
    SHA256_CTX ctx;
    SHA256_Init(&ctx);
#endif
    unsigned char buf[8192],hash[32];
    size_t n,total=0;
    while((n=fread(buf,1,sizeof buf,f))>0) {
        total+=n;
#ifdef __SWITCH__
        sha256ContextUpdate(&ctx,buf,n);
#else
        SHA256_Update(&ctx,buf,n);
#endif
    }
    bool ok=!ferror(f)&&total==expected;
    fclose(f);
#ifdef __SWITCH__
    sha256ContextGetHash(&ctx,hash);
#else
    SHA256_Final(hash,&ctx);
#endif
    string hex;
    for(auto byte:hash) {
        constexpr char digits[]="0123456789abcdef";
        hex+=digits[byte>>4];hex+=digits[byte&15];
    }
    return ok?hex:string{};
}
bool shaOK(const string& path,const Asset& a) {
    return a.sha.size()==64 && fileDigest(path,a.size)==a.sha;
}
}

namespace aio {
void cleanupBootEntry() {
    if(pending() || amsStaged()) return;
    auto path=root+updaterEntry;
    if(loadText(path,256)==updaterConfig) remove(path.c_str());
}
}
