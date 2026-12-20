// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#include "storage.hpp"
// Keep the translation implementation and templates in source for a later release.
#ifndef ONENX_TRANSLATIONS
namespace aio {
void language(string) {}
string tr(const string& key) {return key;}
}
#else
#include <string_view>
#include <algorithm>
#ifdef __SWITCH__
#include <switch.h>
#endif
namespace aio {
static string dictionary;
void language(string code) {
    if(code.empty()) code=loadText(base()+"language.txt",32);
    code.resize(std::min(code.size(),code.find_first_of("\r\n ")));
    if(code.empty()||code=="auto") {
        code="en";
#ifdef __SWITCH__
        if(R_SUCCEEDED(setInitialize())) {
            u64 id=0;
            SetLanguage lang=SetLanguage_ENUS;
            if(R_SUCCEEDED(setGetSystemLanguage(&id)) && R_SUCCEEDED(setMakeLanguage(id,&lang))
               && (lang==SetLanguage_ES||lang==SetLanguage_ES419)) code="es";
            setExit();
        }
#endif
    }
    dictionary.clear();
    if(code.empty()||code.size()>16||code.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_")!=string::npos) return;
    if(code!="en") dictionary=loadText(base()+"lang/"+code+".ini",16384);
    if(dictionary.empty() && code=="es") dictionary=
#include "spanish.inc"
    ;
}
string tr(const string& key) {
    if(dictionary.empty()) return key;
    std::string_view text(dictionary);
    while(!text.empty()) {
        auto n=text.find_first_of("\r\n");
        auto line=text.substr(0,n);
        auto sep=line.find('=');
        if(sep!=string::npos && line.substr(0,sep)==key) {
            auto value=line.substr(sep+1);
            // Notification text is also serialized as a JSON string.
            if(!value.empty() && value.size()<=180 && value.find_first_of("\\\"")==string::npos &&
               std::none_of(value.begin(),value.end(),[](unsigned char c){return c<32;})) return string(value);
            break;
        }
        if(n==string::npos) break;
        text.remove_prefix(n+1);
    }
    for(auto prefix:{"Network error","GitHub limit - retry in","Cannot stage","Cannot write","Backup failed:"})
        if(key.starts_with(string(prefix)+" ")) return tr(prefix)+key.substr(string(prefix).size());
    return key;
}
}
#endif
