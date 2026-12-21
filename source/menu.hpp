// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#pragma once
#include "aio.hpp"
namespace aio {
inline bool removable(const Rows& rows,int i) {
    return i>=0 && i<N && i!=0 && i!=1 && i!=7 && i!=selfIndex &&
        !rows[i].local.empty() && rows[i].local!="-";
}
// Single-project actions must be accepted on the same row of the picker.
// A batch only records a variant here. The batch itself is approved later.
struct BuildPrompt {
    enum class Action { None, Install, Select, Restore };
    string target;
    bool confirming() const {return !target.empty();}
    void cancel() {target.clear();}
    Action press(const Row& row,const string& name,bool multi) {
        const bool restore=name=="stock";
        if(restore) {
            if(multi || row.local.empty() || row.local=="-") return Action::None;
        } else {
            if(name.empty() || !row.eligible()) return Action::None;
            bool available=false;
            for(const auto& a:row.release.choices) if(variantName(a)==name) available=true;
            if(!available) return Action::None;
        }
        if(!confirming()) {target=name;return Action::None;}
        bool accepted=target==name;
        cancel();
        if(!accepted) return Action::None;
        return restore?Action::Restore:multi?Action::Select:Action::Install;
    }
};
// OneNX has a separate confirmation in Options and never joins a homebrew batch.
inline Mask homebrewUpdates(const Rows& rows) {return updates(rows)&~bit(selfIndex);}
struct Menu {
    bool selecting=false,deleting=false;
    Mask checked=0, review=0;
    bool confirming() const { return review!=0; }
    void clear() {if(selecting && !confirming()) checked=0;}
    void pressY(const Rows& rows) {
        if(confirming()) return;
        if(!selecting) selecting=true;
        else if(selectedMask(rows,checked)==checked) review=checked;
    }
    void pressX(const Rows& rows,int focus) {
        if(confirming()) return;
        Mask targets=selecting?checked:(removable(rows,focus)?bit(focus):0);
        if(!targets || targets>>N) return;
        for(int i=0;i<N;i++) if((targets&bit(i))&&!removable(rows,i)) return;
        review=targets;
        deleting=true;
    }
    void project(const Rows& rows,int i) {
        if(i==selfIndex) return;
        if(confirming()) return;
        if(selecting && (rows[i].eligible()||removable(rows,i))) checked^=bit(i);
        else if(!selecting && rows[i].eligible()) review=bit(i);
    }
    void batch(const Rows& rows) {
        if(selecting) pressY(rows);
        else if(!confirming()) review=homebrewUpdates(rows);
    }
    bool back() {
        if(confirming()) {review=0;deleting=false;}
        else if(selecting) *this={};
        else return false;
        return true;
    }
    Mask accept() {
        Mask result=review;
        if(result) *this={};
        return result;
    }
};
}
