// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi. Included inside namespace ui after the action helper.
class GameLine final:public VersionItem {
public:
    GameLine():VersionItem("") {
        // Leave the native value slot empty so the marquee uses the full row.
        setValue("");
        m_listItemHeight=58;
    }
    u16 titleLineHeight() const override {return 32;}
    void showGame(const Game& game) {
        left="v"+std::to_string(game.installed);
        right="v"+std::to_string(game.latest);
        style={Ink::Grey,Ink::Green};
    }
    bool visible=false;
    void draw(tsl::gfx::Renderer* r) override {
        if(!visible) return;
        VersionItem::draw(r);
        constexpr s32 size=18;
        const s32 y=r->getVerticalCenterBaseline(getY()+titleLineHeight(),
            m_listItemHeight-titleLineHeight()-4,size);
        drawPair(r,getX()+19,y,size);
    }
    Element* requestFocus(Element*,tsl::FocusDirection) override {return visible?this:nullptr;}
    void layout(u16 x,u16 y,u16 w,u16 h) override {
        if(visible) VersionItem::layout(x,y,w,h);
        else setBoundaries(x,y,0,0);
    }
};
class GameView final : public tsl::Gui, private GamePage {
    List* list=nullptr;
    OverlayFrame* frame=nullptr;
    ListItem* check=nullptr;
    GameLine* lines[pageSize]{};
    string names[pageSize],versions[pageSize],message;
    std::vector<int> offsets{0};
    bool partial=false;
    bool running=false,online=false;
    Thread thread{};
    std::atomic<bool> done{false};
    Progress progress;

    static size_t boundedLength(const char* s,size_t limit) {size_t n=0;while(n<limit && s[n]) ++n;return n;}
    bool installed(u64 id,Game& game) {
        bool basePresent=false;
        game={id};
        for(int pos=0;!progress.stop;) {
            NsApplicationContentMetaStatus entries[16]{};
            s32 n=0;
            if(R_FAILED(nsListApplicationContentMetaStatus(id,pos,entries,16,&n)) || n<0 || n>16) {partial=true;return false;}
            for(int j=0;j<n;j++) {
                const auto& m=entries[j];
                if(m.storageID!=NcmStorageId_SdCard && m.storageID!=NcmStorageId_BuiltInUser &&
                   m.storageID!=NcmStorageId_GameCard) continue;
                if(m.meta_type==NcmContentMetaType_Application) basePresent=true;
                else if(m.meta_type!=NcmContentMetaType_Patch) continue;
                if(m.version>game.installed) game.installed=m.version;
            }
            if(n<16) break;
            pos+=n;
        }
        return basePresent;
    }
    void scan(FILE* file) {
        partial=false;
        if(R_FAILED(nsInitialize())) {message="Game service unavailable";return;}
        int pos=offsets.back();
        while(!progress.stop && next<0) {
            NsApplicationRecord records[128]{};
            s32 n=0;
            if(R_FAILED(nsListApplicationRecord(records,128,pos,&n)) || n<0 || n>128) {
                message="Cannot read game list";break;
            }
            Game batch[128]{};
            int indices[128],used=0;
            for(int j=0;j<n && !progress.stop;j++) {
                if(installed(records[j].application_id,batch[used])) indices[used++]=pos+j;
            }
            if(used) {
                rewind(file);
                if(!matchGames(file,batch,used,progress)) {
                    count=0;message="Invalid list - press + to retry";break;
                }
                for(int j=0;j<used;j++) append(batch[j],indices[j]);
            }
            pos+=n;
            if(n<128) break;
        }
        if(partial && message.empty()) message="Some games could not be read";
        // One reusable control buffer, never a full library of icons.
        auto* data=budget::room(sizeof(NsApplicationControlData)+96*budget::KiB)?
            static_cast<NsApplicationControlData*>(malloc(sizeof(NsApplicationControlData))):nullptr;
        for(int i=0;i<count && !progress.stop;i++) {
            char id[17];
            snprintf(id,sizeof id,"%016llX",(unsigned long long)games[i].id);
            names[i]=id;
            versions[i]="v"+std::to_string(games[i].installed);
            u64 size=0;
            if(!data || R_FAILED(nsGetApplicationControlData(NsApplicationControlSource_Storage,
                games[i].id,data,sizeof(*data),&size)) || size<sizeof(NacpStruct)) continue;
            NacpLanguageEntry* entry=nullptr;
            if(R_SUCCEEDED(nacpGetLanguageEntry(&data->nacp,&entry)) && entry && entry->name[0])
                names[i].assign(entry->name,boundedLength(entry->name,sizeof entry->name));
            auto& v=data->nacp.display_version;
            if(v[0]) versions[i].assign(v,boundedLength(v,sizeof v));
        }
        free(data);
        nsExit();
    }
    void run() {
        count=0;next=-1;message.clear();
        if(online) {
            offsets.resize(1);
            if(netStart()) {message=refreshGames(progress);netStop();}
            else message="Network unavailable";
        }
        if(progress.stop) return;
        FILE* file=fopen((base()+"versions.txt").c_str(),"rb");
        if(!file) {
            message="No version list - press + to retry";
            return;
        }
        bool cached=!online || !message.empty();
        if(!message.empty()) message="Offline - saved list";
        scan(file);
        fclose(file);
        if(message.empty()) {
            if(!count) message="No updates found";
            if(cached) message+=count?"Saved list":" (saved list)";
        }
    }
    void start(bool download) {
        if(running) return;
        if(!budget::room(budget::stack+128*budget::KiB) || (download && !budget::begin())) {
            frame->setSubtitle("Low memory - try again");return;
        }
        progress.stop=false;done=false;online=download;
        if(R_SUCCEEDED(threadCreate(&thread,[](void* arg){
            auto& view=*static_cast<GameView*>(arg);
            view.run();view.done=true;
        },this,nullptr,budget::stack,0x30,-2))) {
            if(R_SUCCEEDED(threadStart(&thread))) {
                running=true;
                frame->setSubtitle(download?"Checking versions...":"Reading installed games...");
                return;
            }
            threadClose(&thread);
        }
        frame->setSubtitle("Cannot start game scan");
    }
    void join() {threadWaitForExit(&thread);threadClose(&thread);running=false;}
public:
    ~GameView() override {if(running) {progress.stop=true;join();}}
    Element* createUI() override {
        frame=new OverlayFrame("Game Updates","Reading installed games...");
        list=new List();
        check=action(list,new ListItem("Check game updates","\uE0E0",true),[this]{if(!running) start(true);});
        auto* header=new CategoryHeader("Games");
        header->setValue("Installed / Latest");
        list->addItem(header);
        for(int i=0;i<pageSize;i++) {
            lines[i]=action(list,new GameLine(),[this,i]{
                if(running || i>=count) return;
                const auto& g=games[i];
                frame->setSubtitle("Installed "+versions[i]+"  /  Revision v"+std::to_string(g.installed));
            });
        }
        frame->setContent(list);
        struct stat st{};
        start(stat((base()+"versions.txt").c_str(),&st)!=0);
        return frame;
    }
    void update() override {
        if(!running || !done) return;
        join();
        if(progress.stop) {tsl::goBack();return;}
        string pages=count?"Page "+std::to_string(offsets.size()):"";
        if(offsets.size()>1) pages+="  L Prev";
        if(next>=0) pages+="  R Next";
        frame->setSubtitle(pages.empty()?message:pages+"   "+message);
        for(int i=0;i<pageSize;i++) {
            lines[i]->visible=i<count;
            if(i<count) {
                lines[i]->setText(names[i]);
                lines[i]->showGame(games[i]);
            }
        }
        list->childFocused(check);
        requestFocus(check,tsl::FocusDirection::None,false);
        list->invalidate();
    }
    bool handleInput(u64 down,u64,const HidTouchState&,HidAnalogStickState,HidAnalogStickState) override {
        if(running) {
            if(down&KEY_B) progress.stop=true;
            return true;
        }
        if(down&HidNpadButton_Plus) start(true);
        else if((down&HidNpadButton_R) && next>=0) {offsets.push_back(next);start(false);}
        else if((down&HidNpadButton_L) && offsets.size()>1) {offsets.pop_back();start(false);}
        else return false;
        return true;
    }
};
