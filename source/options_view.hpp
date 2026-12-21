// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi. Included inside ui, after the engine and action helper.
class OptionsView final:public tsl::Gui {
    OverlayFrame* frame=nullptr;
    ListItem *delay=nullptr,*duration=nullptr;
    VersionItem* self=nullptr;
    bool confirming=false;
    void refreshSelf() {
        self->setText(confirming?"Confirm OneNX":"Update OneNX");
        self->showRow(engine.rows[selfIndex],engine.busy,false);
    }
    void selfAction() {
        if(engine.busy || engine.needsRestart) return;
        const auto& row=engine.rows[selfIndex];
        if(!row.eligible()) {
            engine.start(0,false,{},selfIndex);
            refreshSelf();
            return;
        }
        if(!confirming) {
            confirming=true;
            const string verb=row.state==Ahead?"Install older OneNX ":row.state==Current?"Reinstall OneNX ":"Install OneNX ";
            frame->setSubtitle(verb+row.release.version+"?   A OK   B Cancel");
            refreshSelf();
            return;
        }
        confirming=false;
        engine.start(bit(selfIndex));
        if(engine.busy) tsl::goBack();
        else refreshSelf();
    }
    bool commit(const Options& next) {
        if(engine.busy || confirming) return false;
        if(!saveOptions(next)) {frame->setSubtitle("Cannot save options to SD");return false;}
        if(next.hos!=options.hos) engine.hos={localHos(),{}};
        options=next;
        clearDisabledAlerts(options);
        ++engine.revision;
        frame->setSubtitle("Saved   ·   \uE0ED  \uE0EE   Adjust time");
        return true;
    }
    void toggle(List* list,const string& name,bool Options::*field) {
        auto item=new ToggleListItem(name,options.*field,"On","Off");
        item->setStateChangedListener([this,item,field](bool state){
            if(state==options.*field) return;
            auto next=options;
            next.*field=state;
            if(!commit(next)) item->setState(options.*field);
        });
        list->addItem(item);
    }
    void step(bool startup,int direction) {
        auto next=options;
        next.step(startup,direction);
        if(commit(next)) values();
    }
    void values() {
        delay->setValue("\uE0ED "+std::to_string(options.delay)+" s \uE0EE");
        duration->setValue("\uE0ED "+std::to_string(options.duration)+" s \uE0EE");
    }
public:
    Element* createUI() override {
        frame=new OverlayFrame("Options","\uE0ED  \uE0EE   Adjust time");
        auto list=new List();
        self=action(list,new VersionItem("OneNX"),[this]{selfAction();});
        refreshSelf();
        toggle(list,"Check updates at boot",&Options::boot);
        delay=action(list,new ListItem("Startup delay"),[this]{step(true,1);});
        toggle(list,"Notifications",&Options::notifications);
        duration=action(list,new ListItem("Notification duration"),[this]{step(false,1);});
        toggle(list,"HOS update checks",&Options::hos);
        values();
        frame->setContent(list);
        return frame;
    }
    void update() override {
        if(!engine.busy) return;
        engine.poll();
        if(engine.busy) {frame->setSubtitle("Checking OneNX...");return;}
        refreshSelf();
        const auto& row=engine.rows[selfIndex];
        frame->setSubtitle(!engine.result.empty()?engine.result:!row.error.empty()?row.error:
            row.state==Newer?"OneNX update available - press A":"OneNX   ·   + Check again");
    }
    bool handleInput(u64 down,u64,const HidTouchState&,HidAnalogStickState,HidAnalogStickState) override {
        auto focus=getFocusedElement();
        if(engine.busy) {
            if(down&KEY_B) engine.p.stop=true;
            return true;
        }
        if(confirming) {
            if((down&KEY_B) || focus!=self) {
                confirming=false;
                refreshSelf();
                frame->setSubtitle("\uE0ED  \uE0EE   Adjust time");
            }
            return true;
        }
        if(focus==self && (down&HidNpadButton_Plus)) {
            engine.start(0,false,{},selfIndex);
            refreshSelf();
            return true;
        }
        if(focus!=delay && focus!=duration) return false;
        if(down&(KEY_LEFT|KEY_RIGHT)) {
            step(focus==delay,(down&KEY_LEFT)?-1:1);
            return true;
        }
        return false;
    }
};
