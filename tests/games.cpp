#include "games.hpp"
#include <cassert>
using namespace aio;
int main(int argc,char** argv) {
    Game games[]={{0x0100000000010000ULL,65536},{0x010000000EEF0000ULL,65536}};
    Progress p;
    FILE* f=tmpfile();
    assert(f);
    fputs("id|version\r\n0100000000010800|393216\r\n0100000000011001|999999\n010000000EEF0800|65536\n",f);
    rewind(f);
    assert(matchGames(f,games,2,p));
    assert(games[0].latest==393216 && games[0].available() && !games[1].available());
    rewind(f);p.stop=true;assert(!matchGames(f,games,2,p));p.stop=false;fclose(f);
    uint64_t id;uint32_t version;
    assert(!parseGameLine("0100000000010800|4294967296",id,version));
    assert(!parseGameLine("bad",id,version));
    if(argc==2) {
        f=fopen(argv[1],"rb");games[0].latest=0;
        assert(matchGames(f,games,2,p) && games[0].latest);
        fclose(f);
    }
    GamePage page;
    page.append({1,1,1},0);
    page.append({2,3,2},1);
    page.append({3,5,0},2);
    assert(page.count==0 && page.next==-1);
    for(int i=3;i<300;i++) {
        page.append({uint64_t(i),1,uint32_t(i%32==0?2:1)},i);
        if(i==287) assert(page.count==8 && page.next==-1);
    }
    assert(page.count==8 && page.next==288);
    for(int i=0;i<8;i++) assert(page.games[i].id==32u*(i+1));
    GamePage second;
    second.append({288,1,2},page.next);
    assert(second.count==1 && second.games[0].id==288 && second.next==-1);
    puts("Game metadata and filtered pagination checks passed");
}
