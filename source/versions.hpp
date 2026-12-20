// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#pragma once
#include "aio.hpp"
namespace aio {
enum class Ink { Theme, Blue, Yellow, Red, Green, Grey };
struct VersionStyle {Ink installed=Ink::Theme, latest=Ink::Theme;};
inline VersionStyle versionStyle(const Row& r) {
    if(r.local=="-") return {Ink::Red,Ink::Theme};
    if(r.stale) return {};
    if(r.state==Ahead) return {Ink::Yellow,Ink::Theme};
    if(r.state==Newer) return {Ink::Grey,Ink::Green};
    return {};
}
}
