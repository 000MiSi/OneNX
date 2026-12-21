# OneNX credits

**OneNX — All In One Updater Overlay**  
Created by **MiSi and ChatGPT**. ChatGPT assisted with development and documentation. The notification artwork was supplied by MiSi and converted to Ultrahand's two 50 × 50 bitmap formats.

OneNX is distributed under [GPL-2.0-only](LICENSE). Third-party work retains its original notices. The source archive includes the modified overlay library. The source archive includes third-party notices in `licenses/`.

## Overlay and platform

| Project | Credit | Role |
| --- | --- | --- |
| [libultrahand](https://github.com/ppkantorski/libultrahand/tree/7572558d23537a983711b99686fe1f6f5782467c) and libultra | ppkantorski and contributors | Overlay framework, rendering, input, notifications and audio. See [GPLv2](LICENSE) and [CC BY 4.0](licenses/CC-BY-4.0.txt). |
| [libtesla](https://github.com/WerWolv/libtesla) | WerWolv and contributors, fork maintained by ppkantorski | Overlay lifecycle and widgets |
| [nx-ovlloader](https://github.com/ppkantorski/nx-ovlloader) | WerWolv, ppkantorski and contributors | Loader and overlay memory configuration |
| [nx-hbloader](https://github.com/switchbrew/nx-hbloader) | switchbrew contributors | Foundation of the overlay loading system |
| [Ultrahand Updater](https://github.com/ppkantorski/Ultrahand-Updater) | ppkantorski and contributors | Final replacement of staged Atmosphère files at reboot |
| [libnx](https://github.com/switchbrew/libnx) | libnx authors and switchbrew contributors | Switch runtime, services, SD access and SHA-256. [Notice](licenses/libnx.md) |
| [devkitPro](https://devkitpro.org/) and [Switch examples](https://github.com/switchbrew/switch-examples) | devkitPro and switchbrew contributors | devkitA64, portlibs, switch-tools, build rules and sysmodule template |
| [stb_truetype](https://github.com/nothings/stb) | Sean Barrett and contributors | Font rasterization. [Notice](licenses/stb_truetype.txt) |

The bundled libultrahand fork keeps the upstream headers and license files. Changes for OneNX include a dynamic footer with a Y action, an embedded notification icon, a fallback chime and limits on audio memory. The OneNX Makefiles build on the libultrahand and devkitPro examples.

## Networking, archives and build tools

| Component | Credit and use |
| --- | --- |
| [curl and libcurl](https://curl.se/) | Daniel Stenberg and contributors. HTTPS via the Switch port. [Notice](licenses/curl.txt) |
| [cJSON](https://github.com/DaveGamble/cJSON) | Dave Gamble and contributors. Release parsing. [Notice](licenses/cJSON.txt) |
| [zlib](https://zlib.net/) | Jean-loup Gailly and Mark Adler. Decompression. [Notice](licenses/zlib.txt) |
| [MiniZip](https://www.winimage.com/zLibDll/minizip.html) | Gilles Vollant, Even Rouault and Mathias Svensson. Reading ZIP archives. [Notice](licenses/MiniZip.txt) |
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) | Mbed TLS contributors. Switch build dependency. [License](licenses/mbedTLS.txt) |
| [GitHub Releases](https://docs.github.com/en/rest/releases) | GitHub and the individual maintainers. Release metadata, assets and published digests |
| [GCC](https://gcc.gnu.org/), [Newlib](https://sourceware.org/newlib/), [GNU Make](https://www.gnu.org/software/make/) and [Info-ZIP](https://infozip.sourceforge.net/) | Compiler, runtime libraries, build and packaging tools |
| [OpenSSL](https://www.openssl.org/), [Python](https://www.python.org/) and the POSIX shell | Desktop checksum tests, release fixtures and package verification |
| [ImageMagick](https://imagemagick.org/) and [Perl](https://www.perl.org/) | Icon conversion during development |

## Supported projects

OneNX checks the releases maintained by the following authors and teams. Their contributors retain credit for the software, documentation and assets in those releases. OneNX downloads project files on request. The OneNX SD archive contains the updater itself, its boot checker and its own icon.

| Homebrew | Repository and maintainers |
| --- | --- |
| Atmosphère | [Atmosphere-NX](https://github.com/Atmosphere-NX/Atmosphere) |
| Hekate and Nyx | [CTCaer](https://github.com/CTCaer/hekate) |
| Horizon OC | [Horizon-OC](https://github.com/Horizon-OC/Horizon-OC) |
| SaltyNX | [masagrator](https://github.com/masagrator/SaltyNX) |
| FPSLocker | [masagrator](https://github.com/masagrator/FPSLocker) |
| ReverseNX-RT | [ppkantorski's fork](https://github.com/ppkantorski/ReverseNX-RT) of [masagrator's project](https://github.com/masagrator/ReverseNX-RT) |
| Status Monitor | [ppkantorski's fork](https://github.com/ppkantorski/Status-Monitor-Overlay) of [masagrator's project](https://github.com/masagrator/Status-Monitor-Overlay) |
| Ultrahand Overlay | [ppkantorski](https://github.com/ppkantorski/Ultrahand-Overlay) |
| MissionControl | [ndeadly](https://github.com/ndeadly/MissionControl) |
| NX-FanControl | [Lightos1](https://github.com/Lightos1/NX-FanControl) |
| ovl-sysmodules | [ppkantorski's fork](https://github.com/ppkantorski/ovl-sysmodules) of [WerWolv's project](https://github.com/WerWolv/ovl-sysmodules) |
| QuickNTP | [ppkantorski's fork](https://github.com/ppkantorski/QuickNTP), based on work by WerWolv and nedex |
| EdiZon-Overlay | [proferabg](https://github.com/proferabg/EdiZon-Overlay) |
| sys-dock | [masagrator](https://github.com/masagrator/sys-dock) |

## Additions in 0.7.0

- [emuMMC Overclocking](https://github.com/dominatorul/emummc-overclocking) and SDBench by dominatorul, based on [emuMMC](https://github.com/m4xw/emuMMC) by m4xw and contributors.
- [Studious Pancake](https://github.com/HookedBehemoth/studious-pancake) and [Ultrahand Commons](https://github.com/ppkantorski/Ultrahand-Overlay/tree/main/common) for the Hekate reboot integration. The adapted RTC source retains its GPLv2 notice.
- Atmosphère-NX for the GPLv2 reboot-service client in `ams_bpc.c` and `ams_bpc.h`, via Ultrahand Commons.
- [THZoria/NX_Firmware](https://github.com/THZoria/NX_Firmware) provides public release tags for the informational HOS version check.
- [Nintendo Support](https://en-americas-support.nintendo.com/app/answers/detail/a_id/22525/) and [Nintendo Japan](https://support.nintendo.com/jp/switch/system_update/index.html) provide public system version information. OneNX is independent of Nintendo.

The OneNX header artwork was supplied by MiSi. The overlay embeds a transparent 168 × 39 RGBA8 copy in assets/packed/wordmark.bin.

## Game version checks

[16BitWonder/NX-Update-Checker](https://github.com/16BitWonder/NX-Update-Checker) by 8BitWonder inspired the NS application scan and patch comparison. OneNX adapts the method for bounded overlay memory. See [MIT license](licenses/NX-Update-Checker.txt). [16BitWonder/nx-versions](https://github.com/16BitWonder/nx-versions) provides public version metadata.
