// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#include "options.hpp"
namespace aio {
static string alertDir() {return root+"config/ultrahand/notifications/";}
bool postBootRow(const Rows& rows,int i,bool& first) {
    if(i<0 || i>=N) return false;
    const auto path=alertDir()+"OneNX-"+std::to_string(i)+".notify";
    const auto& row=rows[i];
    if(row.state!=Newer || row.stale || !notificationUpdates(rows,i) ||
       version(row.release.version)!=row.release.version) {
        remove(path.c_str());
        return true;
    }
    // A check can outlive an options change. Re-read only before delivery.
    const auto settings=readOptions();
    if(!settings.boot || !settings.notifications) {remove(path.c_str());return true;}
    makeDirs(alertDir());
    string data="{\"title\":\"OneNX\",\"text\":\""+notice(rows,i)+
        "\",\"duration\":"+std::to_string(settings.milliseconds())+",\"font_size\":21,\"show_time\":\"false\","
        "\"live\":false,\"silent\":"+(first?"false":"true")+"}";
    if(!saveText(path,data)) return false;
    first=false;
    return true;
}
bool postBootHos(const Hos& hos,bool first) {
    const auto settings=readOptions();
    const auto path=alertDir()+"OneNX-HOS.notify";
    if(!settings.boot || !settings.notifications || !settings.hos || !hos.newer()) {
        remove(path.c_str());return true;
    }
    makeDirs(alertDir());
    return saveText(path,"{\"title\":\"OneNX\",\"text\":\""+hos.alert()+"\",\"duration\":"+
        std::to_string(settings.milliseconds())+",\"font_size\":17,\"silent\":"+(first?"false":"true")+"}");
}
#ifndef __SWITCH__
bool postBootAlerts(const Rows& rows,const Hos& hos) {
    bool first=true,ok=true;
    for(int i=0;i<N;i++) if(!postBootRow(rows,i,first)) ok=false;
    return postBootHos(hos,first)&&ok;
}
#endif
}
