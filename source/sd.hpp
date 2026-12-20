// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#pragma once
#include "aio.hpp"
#include <sys/stat.h>
namespace aio {
inline constexpr auto updaterEntry="bootloader/ini/0000-OneNX.ini";
inline constexpr auto updaterConfig="[OneNX Updater]\npayload=config/ultrahand/payloads/ultrahand_updater.bin\nbootwait=0\n";
inline constexpr const char* amsFiles[]={"atmosphere/package3","atmosphere/stratosphere.romfs"};
inline bool exists(const string& path) {
    struct stat s{};
    return stat(path.c_str(),&s)==0;
}
}
