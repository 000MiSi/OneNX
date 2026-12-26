<p align="center">
  <img src="docs/OneNX.png" alt="OneNX" width="360">
</p>

**OneNX** is an [Ultrahand](https://github.com/ppkantorski/Ultrahand-Overlay) overlay for Nintendo Switch. Compare the homebrew on your microSD card with stable upstream releases, install updates and check game and system versions.

[Download v1.0.2](https://github.com/000MiSi/OneNX/releases/download/v1.0.2/OneNX-v1.0.2-SD.zip) · [Release notes](docs/release-1.0.2.md) · [Build and test](DEVELOPMENT.md) · [Credits](CREDITS.md)

## Install

1. Set up Atmosphère, a compatible overlay loader and Ultrahand with file notification support. Enable notifications and sound in Ultrahand for audible alerts.
2. Extract **OneNX-v1.0.2-SD.zip**. Use Hekate USB Mass Storage (UMS) or FTP to merge **switch**, **atmosphere** and **config** into the root of your microSD card. Keep the existing folders and their other contents.
3. Wait for transfers to finish. Safely eject UMS if used. Boot or restart Atmosphère to start the background checker, then open **OneNX** from Ultrahand.

## Controls

| Task | Action on the main screen |
| --- | --- |
| Install or reinstall | Press **A** on a project, read the target version and press **A** again. **B** cancels. A yellow local version means the release will be a downgrade. |
| Check one version | Highlight a project or **HOS Version** and press **+**. This requests fresh metadata for that row only, subject to GitHub retry limits. It does not install anything. |
| Update installed projects | **Install latest versions** includes only detected installations with newer, verified release metadata. It skips missing projects, identical versions and downgrades. |
| Select several | Press **Y Select**. Use **A** to mark or unmark rows with a check mark. Press **Y Install** or **X Delete** and confirm with **A**. |
| Clear or cancel | **− Clear selection** clears marks. **B** cancels confirmation while keeping the selection. Another **B** exits selection mode. |
| Remove one project | Highlight it and press **X Delete**. Confirm permanent removal with **A** or cancel with **B**. |
| Restart | Save your work and press **A** on **Done**. OneNX requests a system reboot. **B** leaves without requesting a reboot. |

A batch containing a protected or missing project cannot be deleted. A failed or stale release lookup blocks installation. OneNX can still remove a recognized local installation without downloading anything.

## Permanent deletion

**X Delete permanently removes the selected programs and their private settings.** Back up important settings before confirming. OneNX protects itself, Atmosphère, Hekate and the running Ultrahand launcher. It preserves shared directories, unrelated plugins, saves, cheats, existing installation backups and the emuMMC partition. Removing SaltyNX can leave its plugins unusable until you reinstall it.

Removing Horizon OC also removes its private module, settings, overlay and `atmosphere/kips/hoc.kip`. OneNX edits `bootloader/hekate_ipl.ini` in the same transaction, removing direct `kip1=atmosphere/kips/hoc.kip` directives across boot profiles. Other lines and comments are preserved. A conflicting reference in another boot INI, an ambiguous path or an unreadable configuration stops the removal. Shared boot files and Status Monitor remain. Check your boot configuration before restarting.

## Options

Open **Options** below Game Versions. Press **A** to toggle a switch. Use **Left / Right** to change a time or **A** to advance it. The values wrap at the ends. OneNX saves each change in `/config/onenx/options.ini`.

| Setting | Default | Effect |
|---|---|---|
| Check updates at boot | On | Runs one background check after a full boot. Opening OneNX still checks the catalog when this is off. |
| Startup delay | 15 s | 5 to 60 seconds in steps of five, starting when the console gets a network address. |
| Notifications | On | Controls OneNX popups and boot alerts. Release checks continue while muted. |
| Notification duration | 3 s | 1 to 10 seconds in steps of one. Ultrahand controls delivery. |
| HOS update checks | On | Enables HOS lookups and HOS alerts. Off keeps the installed version visible and blocks manual HOS refresh. |

## Updating OneNX

Open **Options → Update OneNX**. Press **+** to refresh OneNX alone. Press **A** to review a release, then **A** to confirm or **B** to cancel. Restart after installation. Your options are preserved.

OneNX reads the latest stable [public release](https://github.com/000MiSi/OneNX/releases/latest). A newer version triggers an alert directing you to Options. **N/A** means GitHub returned no accessible release. The main batch excludes OneNX.

## Background checks

At boot, OneNX looks for a network address immediately. Once connected, it waits 15 seconds by default and checks installed projects once. It queues each update as soon as the result is ready. Only the first alert requests sound. If the console stays offline for a minute, the checker exits. Open OneNX after reconnecting to check manually.

For Hekate, OneNX reads `bootloader/update.bin` on the card. An external injector can have a different version. Press **+** on Hekate to refresh its release.

## Read the version list

**Installed / Latest** shows the version detected on the SD card on the left and the latest stable GitHub release on the right. The running version may differ until you restart.

| Example | Meaning | Press A to |
| --- | --- | --- |
| `3.5.0 / 3.5.1` | An update is available | Review the update |
| `3.5.1 / 3.5.1` | The current release is already installed | Review a reinstall |
| `- / 3.5.1` | The expected file is missing | Review a new installation |
| `? / 3.5.1` | The local file could not be identified | See why installation is blocked |
| `3.5.2 / 3.5.1` | The local version is newer | Confirm a manual downgrade |
| `3.5.1 / Error` | The release check failed | Inspect the error |

| Installed | Latest | Meaning |
| --- | --- | --- |
| Yellow version | Theme color | The SD version is newer. Manual reinstall requires confirmation. |
| Red `-` | Theme color | The project is missing. Install it manually if wanted. |
| Gray version | Green version | A newer stable release is available. |
| Theme color | Theme color | An asterisk identifies a cached version. Only a failed refresh or another error blocks a normally eligible release. |

If Status Monitor has the same version but a different SHA-256 digest, **Reinstall** replaces it with the build from ppkantorski. This case does not trigger an update alert.

## Game Updates

Select **Game Versions** under HOS Version to open **Game Updates**. OneNX reads the current system's application records in the background. It looks for a base game on internal user storage, microSD or an inserted game card. Archived records without base content and standalone DLC are excluded. The scan does not access the other NAND.

Only games with a known, strictly newer patch appear. Games with missing metadata, equal versions or newer installed versions are hidden.

- Game titles use the full row width. Focus a long title to scroll it.
- **Installed / Latest** on the second line compares internal patch revisions in grey and green. The public list supplies numeric revisions only. Press **A** to see the game's installed display version when available.
- **L / R** move between pages of up to eight updates. **B** returns to the main list.
- On first use without a saved list, OneNX downloads [nx-versions](https://github.com/16BitWonder/nx-versions) from GitHub. The check runs locally and never uploads the game list.
- **A** on **Check game updates** or the **+** shortcut refreshes the list and returns to the first page. A saved list can be outdated. **No updates found** applies only to the list checked.
- Offline, use the saved list or copy [versions.txt](https://raw.githubusercontent.com/16BitWonder/nx-versions/master/versions.txt) to `/config/onenx/versions.txt`.

This read-only section excludes game downloads, installations, DLC checks and boot notifications. The homebrew batch and deletion controls never target games.

## HOS compatibility

**HOS Version** shows the running version in blue. A newer release appears in red. Both boot and overlay alerts include the version and a reminder to check compatibility before updating. OneNX reads the stable release tag from [THZoria/NX_Firmware](https://github.com/THZoria/NX_Firmware/releases/latest). If GitHub is unavailable, rate-limited or returns an invalid tag, OneNX tries Nintendo Support in the US and Japan. The result is cached for one hour. A trailing `*` marks a cached number. OneNX never downloads, distributes or installs firmware files.

A newer HOS triggers a notification when both HOS checks and notifications are enabled. The main list stays open. Press A on HOS Version to read the compatibility guide. Wait until Atmosphère, Hekate, Horizon OC, MissionControl and every homebrew you use support that release. A breaking ABI change in libnx or Atmosphère may require updated builds of every affected `.ovl` and `.nro`. OneNX has no compatibility database. The latest release of a project does not guarantee support for a new HOS.

## Overlay memory

OneNX reads Ultrahand's **Overlay Memory** setting and adapts to 4, 6, 8 or 10 MB. You can leave your current setting in place. The updater also checks the available heap before starting each job. If space is tight it can switch to smaller buffers. If the smallest profile cannot fit, it stops before replacing installed files.

OneNX follows Ultrahand's Frosted Glass and full-color preferences. The 4 MB profile uses the low-memory background. At larger sizes libultrahand can fall back if it cannot allocate the effect. The 4 MB profile keeps the update alert and skips optional menu sounds. Oversized sound files are skipped, with a built-in fallback for the notification. These choices apply only inside OneNX. The boot checker runs in its own process.

The boot checker uses its own 768 KiB heap and the smallest transfer buffers on every profile.

## Package compatibility

[Daily package checks](https://github.com/000MiSi/OneNX/actions/workflows/catalog.yml) test the latest releases on temporary SD directories. If a download has changed, highlight the project and press **+**. If a required file is missing or the version differs, OneNX stops before applying the batch. Report the project, release and exact message in [Issues](https://github.com/000MiSi/OneNX/issues).

## Supported projects

| Project | Release source | Files managed |
| --- | --- | --- |
| Atmosphère | [Atmosphere-NX/Atmosphere](https://github.com/Atmosphere-NX/Atmosphere/releases/latest) | Stable ZIP and `bootloader/payloads/fusee.bin`. Preserves active configuration and `atmosphere/reboot_payload.bin`. |
| Hekate | [CTCaer/hekate](https://github.com/CTCaer/hekate/releases/latest) | Standard Nyx ZIP, including `bootloader/update.bin`, system files and icons. Preserves `hekate_ipl.ini`. |
| Horizon OC | [Horizon-OC/Horizon-OC](https://github.com/Horizon-OC/Horizon-OC/releases/latest) | `dist_ext.zip` including the OC module, overlay, `hoc.kip`, `exosphere.bin` and Benchmark Toolbox when included. Boot files are separate from 2.7.0 onward. Legacy packages install the full boot set. Skips bundled Status Monitor. |
| SaltyNX | [masagrator/SaltyNX](https://github.com/masagrator/SaltyNX/releases/latest) | Standard `SaltyNX.zip`. Preserves exceptions and existing flag choices on updates and reinstalls. |
| FPSLocker | [masagrator/FPSLocker](https://github.com/masagrator/FPSLocker/releases/latest) | `FPSLocker.ovl` |
| ReverseNX-RT | [ppkantorski/ReverseNX-RT](https://github.com/ppkantorski/ReverseNX-RT/releases/latest) | `ReverseNX-RT-ovl.ovl` |
| Status Monitor | [ppkantorski/Status-Monitor-Overlay](https://github.com/ppkantorski/Status-Monitor-Overlay/releases/latest) | `Status-Monitor-Overlay.ovl` exclusively from ppkantorski |
| Ultrahand | [ppkantorski/Ultrahand-Overlay](https://github.com/ppkantorski/Ultrahand-Overlay/releases/latest) | `sdout.zip` including the launcher, loader and reloader, language files, bundled sounds, themes, helper payload and assets. |
| MissionControl | [ndeadly/MissionControl](https://github.com/ndeadly/MissionControl/releases/latest) | Stable MissionControl ZIP, system module, Bluetooth and input support files, and configuration template. |
| NX-FanControl | [Lightos1/NX-FanControl](https://github.com/Lightos1/NX-FanControl/releases/latest) | `NX-FanControl.zip` including the overlay and system module. |
| ovl-sysmodules | [ppkantorski/ovl-sysmodules](https://github.com/ppkantorski/ovl-sysmodules/releases/latest) | `ovlSysmodules.ovl` |
| QuickNTP | [ppkantorski/QuickNTP](https://github.com/ppkantorski/QuickNTP/releases/latest) | `QuickNTP.ovl` including release revisions |
| EdiZon-Overlay | [proferabg/EdiZon-Overlay](https://github.com/proferabg/EdiZon-Overlay/releases/latest) | Standalone `ovlEdiZon.ovl` |
| sys-dock | [masagrator/sys-dock](https://github.com/masagrator/sys-dock/releases/latest) | `sys-dock.zip` with the overlay and module. Upgrades preserve the module's startup flag choice. |
| emuMMC OC | [dominatorul/emummc-overclocking](https://github.com/dominatorul/emummc-overclocking/releases/latest) | Selected DDR or SDR variant and SDBench when included |
| OneNX | [000MiSi/OneNX](https://github.com/000MiSi/OneNX/releases/latest) | Versioned SD package |

## Credits and license

OneNX was created by **MiSi and ChatGPT**. MiSi tested OneNX on hardware. ChatGPT assisted with code and documentation. See [Credits](CREDITS.md) for all 16 projects, libraries and tools. OneNX is licensed under [GPL-2.0-only](LICENSE). It uses [libultrahand](https://github.com/ppkantorski/libultrahand) by ppkantorski, based on libtesla by WerWolv. See the [development guide](DEVELOPMENT.md) for the exact revision and third-party notices. The homebrew projects listed above are downloaded from their respective authors.
