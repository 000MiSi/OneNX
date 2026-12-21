// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#define TESLA_INIT_IMPL
#include <exception_wrap.hpp>
#include <tesla.hpp>
#include "wordmark_bin.h"
#include "menu.hpp"
#include "storage.hpp"
#include "budget.hpp"
#include "versions.hpp"
#include "games.hpp"
#include "options.hpp"
#include <bit>

namespace ui {
using namespace aio;
using namespace tsl::elm;
static string count(Mask m){return std::to_string(std::popcount(m));}

static Options options;
static void toast(const string& msg,bool sound=false) {
    if(options.notifications && tsl::notification) tsl::notification->showNow(tr(msg),21,"OneNX",options.milliseconds(),false,{},{},{},!sound);
}
// Only the worker touches work/result while running. The UI owns displayed rows.
struct Engine {
    Rows rows, work;
    Hos hos,checkedHos;
    string picked;
    bool deleting=false,needsRestart=false;
    Thread thread{};
    Progress p;
    std::atomic<bool> done{false};
    bool busy=false,started=false;
    Mask job=0;
    int target=-1; // -1 checks everything, N checks HOS alone.
    bool includes(int i) const {return target<0 || target==i;}
    CheckMode mode=CheckMode::Open;
    string result,status="Check for updates";
    unsigned revision=1,configured=4;
    static void worker(void* raw) {
        auto& self=*static_cast<Engine*>(raw);
        if(self.deleting) self.result=eraseProjects(self.work,self.job,self.p);
        else if(!budget::room(budget::network(budget::work())+320*budget::KiB)) self.result=budget::low;
        else if(!netStart()) self.result="Could not start networking";
        else {
            if(self.job) self.result=install(self.work,self.job,self.p,fetch);
            else if(self.target!=N) self.result=check(self.work,self.p,self.mode,nullptr,self.target);
            if(options.hos && !self.job && self.includes(N) && !self.p.stop) {
                checkHos(self.checkedHos,self.p,self.mode);
                if(self.target==N && (self.checkedHos.cached || self.checkedHos.latest.empty()))
                    self.result=self.checkedHos.cached?"HOS unavailable. Showing cache":"HOS check failed";
            }
            netStop();
        }
        if(!self.p.stop) {
            if(!self.job) {
                if(self.target<0 && self.p.index<0) {
                    for(int i=0;i<N;i++) {
                        self.p.index=i;
                        self.work[i].error=self.result;
                        classify(self.work[i],catalog[i]);
                    }
                }
                makeDirs(base());
                saveText(base()+"check.log",checkReport(self.work,self.result,self.configured,false)+self.checkedHos.report());
                Mask m=notificationUpdates(self.work,self.target);
                bool first=true;
                for(int i=0;i<N;i++) if(m&bit(i)) {
                    // Queue separate cards so every project gets a readable name.
                    if(options.notifications && tsl::notification) tsl::notification->show(notice(self.work,i),21,20,{},"OneNX",
                        options.milliseconds(),false,false,false,{},{},{},!first);
                    first=false;
                }
                if(options.notifications && options.hos && self.includes(N) && self.checkedHos.newer() && tsl::notification)
                    tsl::notification->show(self.checkedHos.alert(),
                        17,20,{},"OneNX",options.milliseconds(),false,false,false,{},{},{},!first);
                if(!self.result.empty()) toast(self.result);
            } else if(self.result.empty()) {
                if(self.deleting && self.job==bit(emuIndex)) toast("emuMMC OC removed. Restart the console.");
                else toast(self.deleting?"Deleted. Restart the console.":"Installation complete. Restart the console.");
            }
            else {
                int i=self.p.index;
                toast((i>=0&&!self.p.applying?string(catalog[i].title)+" · ":"")+tr(self.result));
            }
        }
        self.done=true;
    }
    void start(Mask m=0,bool erase=false,const string& variant={},int only=-1) {
        if(busy) return;
        if(only==N && !options.hos) {toast("HOS checks disabled");return;}
        target=only;
        mode=target>=0?CheckMode::Single:started?CheckMode::Manual:CheckMode::Open;
        started=true;
        if(m&&pending()) {toast("Check PENDING before installing");return;}
        if(!budget::begin()) {
            status=budget::low;
            ++revision;
            return;
        }
        deleting=erase;
        if(!m) checkedHos=includes(N)?Hos{localHos(),{}}:hos;
        job=m; work=(m||target>=0)?rows:Rows{};
        if(!erase && (m&bit(emuIndex)) && !variant.empty() && !chooseBuild(work[emuIndex].release,variant)) {
            toast("Cannot install this selection");
            return;
        }
        p.stop=false; p.index=-1; p.percent=-1; p.applying=false;
        p.phase=Connecting; result.clear(); done=false;
        if(R_SUCCEEDED(threadCreate(&thread,worker,this,nullptr,budget::stack,0x30,-2))) {
            if(R_SUCCEEDED(threadStart(&thread))) {busy=true;revision++;return;}
            threadClose(&thread);
        }
        toast("Could not start the network thread");
    }
    void join() {
        threadWaitForExit(&thread);
        threadClose(&thread);
        busy=false;
    }
    void poll() {
        if(!started) start();
        if(!busy||!done) return;
        join();
        if(!job && !p.stop && includes(N) && (target<0 || !checkedHos.latest.empty())) hos=checkedHos;
        if(p.index>=0 && (job||!p.stop)) rows=std::move(work);
        work=Rows{};
        needsRestart=(job && result.empty()) || amsStaged();
        status=needsRestart?"Done":(!job||result.empty())?"Check again":result;
        revision++;
    }
    void stop() {if(busy){p.stop=true; join();}}
    string progress() {
        if(p.stop&&!p.applying) return "Canceling...";
        int i=p.index, pc=p.percent;
        if(deleting) return "Deleting...";
        if(target>=0) return string("Checking ")+(target==N?"HOS":catalog[target].title);
        if(i<0) return "Connecting...";
        if(!job) return tr("Checking")+" "+std::to_string(i+1)+"/"+std::to_string(N);
        auto suffix=pc>=0?" "+std::to_string(pc)+"%":"";
        switch(p.phase.load()) {
            case Downloading: return string(catalog[i].title)+suffix;
            case Verifying: return tr("Verifying")+suffix;
            case Extracting: return tr("Extracting")+suffix;
            case Saving: return tr("Backing up")+suffix;
            case Applying: return tr("Installing")+suffix;
            case Restoring: return "Restoring files...";
            default: return "Preparing...";
        }
    }
};
static Engine engine;
// Keep the full pair in ListItem for measurement and scrolling. On refresh
// cache the two visible parts so the draw loop never splits strings.
class VersionItem:public ListItem {
protected:
    string left,right;
    VersionStyle style;
    static tsl::Color color(Ink ink) {
        switch(ink) {
            case Ink::Blue:return {4,10,15,15};
            case Ink::Yellow:return {15,13,3,15};
            case Ink::Red:return {15,4,4,15};
            case Ink::Green:return {4,14,7,15};
            case Ink::Grey:return {10,10,10,15};
            default:return tsl::defaultTextColor;
        }
    }
public:
    explicit VersionItem(const string& name,bool mini=true):ListItem(name,"...",mini){}
    void showHos(const Hos& h) {
        left=h.local.empty()?"?":h.local;
        right=options.hos?h.value():"Off";
        style={h.local.empty()?Ink::Theme:Ink::Blue,h.newer()?Ink::Red:Ink::Theme};
        setValue(left+" / "+right);
    }
    void showRow(const Row& row,bool checking,bool faint) {
        string pair=checking?"...":versionPair(row);
        setValue(pair,faint);
        auto cut=pair.find(" / ");
        style=cut==string::npos?VersionStyle{}:versionStyle(row);
        if(cut!=string::npos) {
            left=pair.substr(0,cut);
            right=pair.substr(cut+3);
        }
    }
    void drawValue(tsl::gfx::Renderer* renderer,s32 offset,bool clicked) override {
        if(style.installed==Ink::Theme && style.latest==Ink::Theme) {
            ListItem::drawValue(renderer,offset,clicked);
            return;
        }
        constexpr s32 size=valueFontSize;
        s32 x=getX()+m_maxWidth+47;
        s32 y=renderer->getVerticalCenterBaseline(getY(),m_listItemHeight,size);
        drawPair(renderer,x,y,size);
    }
protected:
    void drawPair(tsl::gfx::Renderer* renderer,s32 x,s32 y,s32 size) {
        x+=renderer->drawString(left,false,x,y,size,color(style.installed)).first;
        x+=renderer->drawString(" / ",false,x,y,size,tsl::textSeparatorColor).first;
        renderer->drawString(right,false,x,y,size,color(style.latest));
    }
};
template<class Item>
static Item* action(List* list,Item* item,std::function<void()> fn) {
    item->setClickListener([fn=std::move(fn)](u64 keys){
        if(!(keys&KEY_A) || (keys&(KEY_Y|KEY_B|KEY_X|KEY_MINUS))) return false;
        fn(); return true;
    });
    list->addItem(item);return item;
}
#include "game_view.hpp"
#include "options_view.hpp"
class HosView final:public tsl::Gui {
public:
    Element* createUI() override {
        const auto& h=engine.hos;
        auto frame=new OverlayFrame("HOS Version  "+h.local+" / "+h.value(),
            tr(h.newer()?"HOS update available":"Information only"));
        std::vector<string> lines;
        for(auto line:{"Wait for compatibility before","updating HOS. Check these first:",
            "Atmosphère, Hekate, Horizon OC,","MissionControl","and all other homebrew.",
            "An ABI change in libnx or","Atmosphère may require new","builds of every .ovl and .nro."})
            lines.push_back(tr(line));
        auto l=new List();
        l->addItem(new CustomDrawer([lines=std::move(lines)](tsl::gfx::Renderer* r,s32 x,s32 y,s32,s32) {
            for(size_t i=0;i<lines.size();i++) {
                int size=20;
                while(size>13 && r->getTextDimensions(lines[i],false,size).first>380) --size;
                r->drawString(lines[i],false,x+8,y+40+int(i)*33+(i>4?23:0),size,
                    (i==2||i==3)?tsl::Color{15,13,3,15}:tsl::defaultTextColor);
            }
        }),335);
        action(l,new ListItem(tr("Back"),"\uE0E1"),[]{tsl::goBack();});
        frame->setContent(l);
        return frame;
    }
};
class BuildView final:public tsl::Gui {
    static constexpr auto hint="Check SD compatibility and stability";
    OverlayFrame* frame=nullptr;
    ListItem* current=nullptr;
    BuildPrompt prompt;
    bool multi;
    string value(const string& name) const {
        const auto& row=engine.rows[emuIndex];
        return name=="stock"?"\uE0E0":row.release.version+(row.cached?"*":"")+"  \uE0E0";
    }
    void reset() {
        if(current) current->setValue(value(prompt.target));
        current=nullptr;
        prompt.cancel();
        frame->setSubtitle(hint);
        ult::OK="OK";
        ult::BACK="Back";
    }
    void pick(ListItem* item,const string& name) {
        if(engine.busy) return;
        if(current && item!=current) {reset();return;}
        const auto& row=engine.rows[emuIndex];
        const auto task=prompt.press(row,name,multi);
        if(task==BuildPrompt::Action::None) {
            if(!prompt.confirming()) return;
            current=item;
            const bool restore=name=="stock";
            string verb=restore?"Restore":multi?"Select":row.state==Missing?"Install":"Reinstall";
            string question=restore?"Remove emuMMC OC and restore Hekate?":
                (row.state==Ahead?"Older version · ":"")+verb+" "+name+" "+row.release.version+"?";
            frame->setSubtitle(question);
            item->setValue("\uE0E0 "+verb);
            ult::OK=verb;
            ult::BACK="Cancel";
            return;
        }
        if(task==BuildPrompt::Action::Select) engine.picked=name;
        else {
            bool restore=task==BuildPrompt::Action::Restore;
            engine.start(bit(emuIndex),restore,restore?string{}:name);
        }
        tsl::goBack();
    }
    void add(List* list,const string& name,const string& label) {
        auto item=new ListItem(label,value(name),name!="stock");
        action(list,item,[this,item,name]{pick(item,name);});
    }
public:
    explicit BuildView(bool selecting):multi(selecting){}
    Element* createUI() override {
        frame=new OverlayFrame("emuMMC OC",hint);
        auto l=new List();
        const auto& row=engine.rows[emuIndex];
        reset();
        if(row.eligible()) for(auto label:builds) for(const auto& asset:row.release.choices) {
            if(variantName(asset)==label) add(l,label,string(row.variant==label?"\uE14B ":"")+label);
        }
        if(!multi && removable(engine.rows,emuIndex)) {
            if(!row.eligible()) {
                auto status=new CategoryHeader("Offline restore");
                l->addItem(status);
            }
            add(l,"stock","Restore Hekate original");
        }
        frame->setContent(l);
        return frame;
    }
    bool handleInput(u64 down,u64,const HidTouchState&,HidAnalogStickState,HidAnalogStickState) override {
        if(!prompt.confirming()) return false;
        if(down&KEY_B) reset();
        return true;
    }
};
// Hide the check action during multi-select without rebuilding the list or
// losing scroll position. Minus is the only clear action.
class CheckAction final:public ListItem {
public:
    using ListItem::ListItem;
    bool hidden=false;
    void layout(u16 x,u16 y,u16 w,u16 h) override {
        if(hidden) setBoundaries(getX(),getY(),0,0);
        else ListItem::layout(x,y,w,h);
    }
    void draw(tsl::gfx::Renderer* r) override {if(!hidden) ListItem::draw(r);}
    Element* requestFocus(Element*,tsl::FocusDirection) override {return hidden?nullptr:this;}
};
class Main final:public tsl::Gui {
    OverlayFrame* frame=nullptr;
    List* list=nullptr;
    CheckAction* checkItem=nullptr;
    ListItem *allItem=nullptr;
    VersionItem* hosItem=nullptr;
    VersionItem* entries[N]{};
    Menu menu;
    string variant;
    Element* origin=nullptr;
    unsigned shown=0;
    string progress;
    static constexpr auto iconA="\uE0E0";
    static string defaultHint(){return "v" APP_VERSION;}
    void refresh() {
        shown=engine.revision;
        const auto& rows=engine.rows;
        const bool confirm=menu.confirming(),multi=menu.selecting;
        const bool ready=engine.needsRestart&&!engine.busy;
        const bool active=!confirm&&!engine.busy&&!ready;
        const Mask marks=confirm?menu.review:menu.checked;
        const string n=count(marks);
        const string verb=confirm?tr(menu.deleting?"Delete":confirmLabel(rows,marks)):"";
        tsl::oneNxSelecting.store(multi);
        if(checkItem->hidden!=multi) {
            if(multi && getFocusedElement()==checkItem) {
                list->childFocused(allItem);
                requestFocus(allItem,tsl::FocusDirection::None,false);
            }
            checkItem->hidden=multi;
            list->invalidate();
        }
        ult::GAP_1="   ";ult::GAP_2=" ";
        frame->setYLabel(active?tr(multi?"Install":"Select"):"");
        frame->setXLabel(active?tr("Delete"):"");
        ult::BACK=tr(confirm||multi?"Cancel":"Back");
        ult::OK=confirm?verb:tr(ready?"Restart":multi?"Mark":"OK");
        string hint=ready?tr("Restart the console"):defaultHint();
        if(active && !engine.job && !engine.result.empty()) hint=engine.result;
        if(confirm) {
            string target=n+" "+tr("projects");
            if(std::has_single_bit(marks)) {
                const int i=std::countr_zero(marks);
                target=catalog[i].title;
                if(!menu.deleting) target+=" "+rows[i].release.version;
            }
            if((marks&bit(emuIndex))&&!menu.deleting)
                target+=" "+(variant.empty()?rows[emuIndex].variant:variant);
            if(menu.deleting) {
                hint=tr("Permanent deletion")+" · "+target+" "+tr("and settings")+"?";
                if(marks&bit(2)) hint+=" · "+tr("Remove hoc.kip from hekate_ipl.ini");
            }
            else hint=((marks&matches(rows,Ahead))?tr("Older version")+" · ":"")+verb+" "+target+"?";
        } else if(multi) hint=n+" "+tr("selected")+"   ·   \uE0B6 "+tr("Clear selection");
        frame->setSubtitle(hint);
        checkItem->setText(tr(engine.status)+(ready?" · "+tr("Restart the console"):""));
        checkItem->setValue(engine.busy?"":iconA);
        allItem->setText(tr(multi?"Install":"Install latest versions"));
        const Mask available=multi?marks:homebrewUpdates(rows);
        allItem->setValue(engine.busy?"...":count(available)+"  "+(multi?"\uE0E3":iconA),!available);
        const auto& h=engine.hos;
        hosItem->showHos(h);
        for(int i=0;i<N;i++) {
            const auto& row=rows[i];
            string prefix;
            if(marks&bit(i)) prefix=menu.deleting?"− ":"\uE14B ";
            string label=prefix+catalog[i].title;
            if(i==emuIndex) {
                const auto& current=variant.empty()?row.variant:variant;
                label+=current.empty()?"  ›":" · "+current;
            }
            if(!entries[i]) continue;
            entries[i]->setText(label);
            entries[i]->showRow(row,engine.busy&&!engine.job&&engine.includes(i),
                !(marks&bit(i)) && row.state!=Newer && row.state!=Different);
        }
        progress.clear();
    }
    void review(Element* from,bool erase=false) {
        if(menu.confirming()) origin=from;
        else if(erase) toast("Protected or not installed");
        else if(menu.selecting && menu.checked) toast("Cannot install this selection");
        else toast(menu.selecting?"Select at least one project":"No updates available");
        refresh();
    }
    void click(ListItem* item,int index=-1) {
        if(engine.busy) return;
        if(engine.needsRestart) {
            if(item==checkItem) {
                const auto failure=restartConsole();
                frame->setSubtitle(tr(failure));
                toast(failure);
            }
            else toast("Restart needed");
            return;
        }
        if(menu.confirming()) {
            const bool erase=menu.deleting;
            if(item==origin) engine.start(menu.accept(),erase,variant);
            else menu.back();
            if(!menu.selecting) variant.clear();
            origin=nullptr;
            refresh();
            return;
        }
        if(item==hosItem) {
            if(!menu.selecting) tsl::changeTo<HosView>();
            return;
        }
        if(item==checkItem) {
            if(menu.selecting) return;
            engine.start();
        }
        else if(item==allItem) {
            menu.batch(engine.rows);
            review(item);
            return;
        } else {
            const Row& r=engine.rows[index];
            if(index==emuIndex && !(menu.checked&bit(index)) &&
               (r.eligible() || (!menu.selecting && removable(engine.rows,index)))) {
                engine.picked.clear();
                shown=0;
                tsl::changeTo<BuildView>(menu.selecting);
                return;
            }
            if(r.eligible() || (menu.selecting && removable(engine.rows,index))) {
                menu.project(engine.rows,index);
                if(index==emuIndex) variant.clear();
                if(menu.confirming()) origin=item;
            }
            else if(r.stale) toast("* Cached · "+r.error);
            else if(r.state==Staged) toast("Restart needed");
            else if(r.state==Failed) toast(r.error.empty()?"Check again":r.error);
            else if(r.state==Unknown) toast("Unknown installed version");
            else toast("Check again");
        }
        refresh();
    }
public:
    Element* createUI() override {
        list=new List();
        checkItem=action(list,new CheckAction(tr("Check for updates"),iconA),[this]{click(checkItem);});
        allItem=action(list,new ListItem(tr("Install latest versions")),[this]{click(allItem);});
        hosItem=new VersionItem("HOS Version",false);
        action(list,hosItem,[this]{click(hosItem);});
        action(list,new ListItem("Game Versions","›",true),[this]{
            if(!engine.busy && !engine.needsRestart && !menu.selecting && !menu.confirming()) tsl::changeTo<GameView>();
        });
        action(list,new ListItem("Options","›",true),[this]{
            if(!engine.busy && !engine.needsRestart && !menu.selecting && !menu.confirming())
                tsl::changeTo<OptionsView>();
        });
        auto* header=new CategoryHeader("Homebrew");
        header->setValue(tr("Installed / Latest"));
        list->addItem(header);
        for(int i=0;i<N;i++) if(i!=selfIndex)
            entries[i]=action(list,new VersionItem(catalog[i].title),[this,i]{click(entries[i],i);});
        frame=new OverlayFrame("OneNX",defaultHint());
        frame->titleBitmap=wordmark_bin;
        frame->setContent(list);
        return frame;
    }
    void update() override {
        engine.poll();
        if(!engine.picked.empty()) {
            variant=std::move(engine.picked);
            engine.picked.clear();
            if(menu.selecting) menu.project(engine.rows,emuIndex);
            shown=0;
        }
        if(shown!=engine.revision) {
            if(engine.needsRestart && !engine.busy) {
                menu={};
                list->setFocusedIndex(list->getIndexInList(checkItem));
                requestFocus(checkItem,tsl::FocusDirection::None,false);
            }
            refresh();
        }
        if(engine.busy) {
            auto next=engine.progress();
            if(progress!=next) {
                ult::BACK=tr(engine.p.applying?"Wait":"Cancel");
                progress=next;
                checkItem->setText(tr(next));
                checkItem->setValue(engine.p.applying?"":"\uE0E1 "+tr("Cancel"));
                frame->setSubtitle(tr(next));
            }
        }
    }
    bool handleInput(u64 down,u64,const HidTouchState&,HidAnalogStickState,HidAnalogStickState) override {
        if(engine.busy) {
            if((down&KEY_B)&&!engine.p.applying) engine.p.stop=true;
            return down&(KEY_B|KEY_Y|KEY_X|KEY_MINUS);
        }
        if(down&KEY_B) {
            if(!menu.back()) return false;
            if(!menu.selecting) variant.clear();
            origin=nullptr;
            refresh();
            return true;
        }
        if(menu.confirming()||engine.needsRestart) return true;
        if((down&KEY_MINUS)&&menu.selecting) {
            menu.clear();variant.clear();refresh();return true;
        }
        auto* focus=getFocusedElement();
        if((down&HidNpadButton_Plus)&&focus) {
            int only=focus==hosItem?N:-1;
            for(int i=0;i<N;i++) if(entries[i]==focus) only=i;
            if(only>=0) engine.start(0,false,{},only);
            return true;
        }
        if((down&KEY_X)&&focus) {
            int index=-1;
            for(int i=0;i<N;i++) if(entries[i]==focus) index=i;
            menu.pressX(engine.rows,index);
            review(focus,true);
            return true;
        }
        if((down&KEY_Y)&&focus) {
            bool wasSelecting=menu.selecting;
            menu.pressY(engine.rows);
            if(wasSelecting) review(focus);
            else refresh();
            return true;
        }
        return false;
    }
};
class App final:public tsl::Overlay {
public:
    void initServices() override {
        SetSysFirmwareVersion fw{};
        if(R_SUCCEEDED(setsysGetFirmwareVersion(&fw)) && !hosversionGet())
            hosversionSet(MAKEHOSVERSION(fw.major,fw.minor,fw.micro));
        cleanupBootEntry();
        options=readOptions();
        clearDisabledAlerts(options);
        // Keep Ultrahand's parsed glass preferences and loader memory guards.
        const auto launcher=static_cast<uint64_t>(ult::currentHeapSize);
        engine.configured=configuredMB(budget::profiles[budget::choose(launcher,10*budget::MiB)].mb);
        budget::display=budget::choose(engine.configured*budget::MiB,budget::available());
        ult::limitedMemory=ult::limitedMemory || budget::ui().mb==4;
        ult::expandedMemory=ult::expandedMemory && budget::ui().mb>=8;
        ult::furtherExpandedMemory=ult::furtherExpandedMemory && budget::ui().mb>=10;
        ult::reinitializeLangVars();
        ult::translationCache.clear();
        language();
    }
    void exitServices() override {engine.stop();}
    std::unique_ptr<tsl::Gui> loadInitialGui() override {return initially<Main>();}
};
}
int main(int argc,char** argv) {
    // The 448 x 720 RGBA4444 double buffer uses 768 aligned rows.
    // Probe for a contiguous span including the NV transfer block before
    // entering the renderer, whose framebuffer creation is a fatal check.
    constexpr size_t screen=448*768*2*2+0x15000;
    void* probe=nullptr;
    if(aio::budget::room(screen+512*aio::budget::KiB))
        probe=aligned_alloc(4096,screen);
    if(!probe) {
        constexpr auto launcher="sdmc:/switch/.overlays/ovlmenu.ovl";
        envSetNextLoad(launcher,launcher);
        return 0;
    }
    free(probe);
    return tsl::loop<ui::App>(argc,argv);
}
