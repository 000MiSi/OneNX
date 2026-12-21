// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi. Version format and patch matching adapted from
// 16BitWonder/NX-Update-Checker (see licenses/NX-Update-Checker.txt).
#pragma once
#include "aio.hpp"
#include <cstdio>
#include <cstring>
namespace aio {
struct Game {
    uint64_t id=0;
    uint32_t installed=0,latest=0;
    bool available() const { return latest>installed; }
};
inline bool parseGameLine(const char* line,uint64_t& id,uint32_t& v) {
    if(strlen(line)<18 || line[16]!='|') return false;
    id=0;
    for(int i=0;i<16;++i) {
        char c=line[i];
        unsigned d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:16;
        if(d>15) return false;
        id=(id<<4)|d;
    }
    const char* p=line+17;
    if(*p<'0'||*p>'9') return false;
    uint64_t n=0;
    while(*p>='0'&&*p<='9') {
        n=n*10+(*p++-'0');
        if(n>UINT32_MAX) return false;
    }
    if(*p=='\r') ++p;
    if(*p=='\n') ++p;
    v=uint32_t(n);
    return !*p;
}
// Page offsets refer to application records. Keep scanning past unchanged
// titles until an actual ninth update establishes the next page.
struct GamePage {
    static constexpr int pageSize=8;
    Game games[pageSize]{};
    int count=0,next=-1;
    void append(const Game& game,int record) {
        if(!game.available() || next>=0) return;
        if(count==pageSize) next=record;
        else games[count++]=game;
    }
};
// Stream the version file against a bounded batch of installed titles.
inline bool matchGames(FILE* f,Game* games,int count,Progress& progress) {
    char line[80];
    if(!f || !fgets(line,sizeof line,f) || strcspn(line,"\r\n")!=10 ||
       strncmp(line,"id|version",10)) return false;
    bool valid=false;
    while(!progress.stop && fgets(line,sizeof line,f)) {
        uint64_t id; uint32_t version;
        if(!parseGameLine(line,id,version)) return false;
        if((id&0xfff)!=0x800) continue;
        valid=true;
        for(int i=0;i<count;i++) if((games[i].id|0x800)==id && games[i].latest<version)
            games[i].latest=version;
    }
    return valid && !progress.stop && !ferror(f);
}
string refreshGames(Progress&);
}
