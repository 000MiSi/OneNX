// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#include "options.hpp"
namespace aio {
bool postBootAlerts(const Rows& rows,const Hos& hos) {
    const auto settings=readOptions();
    clearDisabledAlerts(settings);
    if(!settings.boot || !settings.notifications) return true;
    const auto duration=std::to_string(settings.milliseconds());
    const string dir=root+"config/ultrahand/notifications/";
    makeDirs(dir);
    const Mask mask=notificationUpdates(rows);
    bool first=true,ok=true;
    for(int i=0;i<N;i++) {
        // One file per app, bounded queue. Name prefix selects OneNX.rgba.
        const string path=dir+"OneNX-"+std::to_string(i)+".notify";
        if(!(mask&bit(i))) {
            remove(path.c_str());
            continue;
        }
        // Titles come from the fixed catalog. Only numeric release versions
        // accepted by version() can enter the notification.
        if(version(rows[i].release.version)!=rows[i].release.version) continue;
        string data="{\"title\":\"OneNX\",\"text\":\""+notice(rows,i)+
            "\",\"duration\":"+duration+",\"font_size\":21,\"show_time\":\"false\","
            "\"live\":false,\"silent\":"+(first?"false":"true")+"}";
        if(saveText(path,data)) first=false;
        else ok=false;
    }
    string path=dir+"OneNX-HOS.notify";
    if(!settings.hos || !hos.newer()) remove(path.c_str());
    else if(!saveText(path,"{\"title\":\"OneNX\",\"text\":\""+hos.alert()+"\",\"duration\":"+duration+",\"font_size\":17,\"silent\":"+
                (first?"false":"true")+"}")) ok=false;
    return ok;
}
}
