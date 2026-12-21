<p align="center">
  <img src="docs/OneNX.png" alt="OneNX" width="360">
</p>

**All in one Switch homebrew updater Overlay** · Created by **MiSi** · [Credits](CREDITS.md)

An [Ultrahand](https://github.com/ppkantorski/Ultrahand-Overlay) overlay for Nintendo Switch systems running custom firmware. Compare installed homebrew versions with stable GitHub releases, download updates, or reinstall a release you already have.

**v0.8.0 beta** · [Release notes](CHANGELOG.md) · [Build and test](DEVELOPMENT.md) · [Recovery](#backups-and-recovery)

> **Hardware testing is still pending.** The overlay builds for ARM64. Desktop tests use real release files and a temporary SD card directory. Back up your microSD card to a computer before changing boot files or system modules.

<p align="center">
  <img src="docs/overlay.png" width="336" alt="OneNX main menu with Hekate and SaltyNX updates">
  <br><em>Desktop preview with sample versions. Appearance varies with the Ultrahand theme.</em>
</p>

## Install or upgrade

**Upgrading from Switch AIO?** Finish any staged Atmosphère update in **Ultrahand → Packages → Switch AIO** first. If you have an unresolved `PENDING` file, follow [Backups and recovery](#backups-and-recovery) first. Keep your old backups in `/config/switch-aio/`. With the console powered off, remove the old `/switch/.overlays/SwitchAIO.ovl` to avoid a duplicate entry.

1. Set up Atmosphère, Ultrahand with file notification support, and a compatible overlay loader. Make sure notifications and sound are enabled in Ultrahand.
2. With the console off, merge **all three folders** from `OneNX-v0.8.0-SD.zip` into the microSD root. Keep the existing contents of `switch`, `atmosphere` and `config`. Replace the matching OneNX files.
3. Boot into Atmosphère. The background check starts automatically. Open **OneNX** from Ultrahand to browse 15 homebrew projects. OneNX itself is under **Options**.

| File on the SD card | Purpose |
| --- | --- |
| `/switch/.overlays/OneNX.ovl` | Main screen and installer |
| `/atmosphere/contents/4200004F4E454E58/exefs.nsp` | One-time background check |
| `/atmosphere/contents/4200004F4E454E58/flags/boot2.flag` | Start the checker at boot |
| `/config/ultrahand/assets/notifications/OneNX.rgba` | 50 × 50 icon for boot alerts |

When upgrading from 0.7.0, replace both the overlay and the boot checker. The old `cache/checking` folder and any saved language preference are ignored. Keep your backups, recovery journals and cached metadata.

## Overlay memory

OneNX reads Ultrahand's **Overlay Memory** setting and adapts to 4, 6, 8 or 10 MB. You can leave your current setting in place. The updater also checks the available heap before starting each job. If space is tight it can switch to smaller buffers. If the smallest profile cannot fit, it stops before replacing installed files.

OneNX follows Ultrahand's Frosted Glass and full-color preferences. The 4 MB profile uses the low-memory background. At larger sizes libultrahand can fall back if it cannot allocate the effect. The 4 MB profile keeps the update alert and skips optional menu sounds. Oversized sound files are skipped, with a built-in fallback for the notification. These choices apply only inside OneNX. The boot checker runs in its own process.

Both components read the overlay setting in `/config/nx-ovlloader/heap_size.bin`. The overlay may step down when free memory is low. The background checker only reports the setting. It keeps its own 768 KiB heap and uses the smallest transfer buffers on every profile. This setting never reserves an additional 4–10 MB for the checker.

After a check, see `/config/onenx/check.log` for the configured size, actual overlay profile and transfer profile. The boot checker writes `/config/onenx/boot.log`. Both logs identify the source of each result and record individual errors.

## Options

Open **Options** below Game Versions. Press **A** to toggle a switch. Use **Left / Right** to change a time or **A** to advance it. The values wrap at the ends. OneNX saves each change in `/config/onenx/options.ini`.

| Setting | Default | Effect |
|---|---|---|
| Check updates at boot | On | Runs one background check after a full boot. Opening OneNX still checks the catalog when this is off. |
| Startup delay | 15 s | 5 to 60 seconds in steps of five, starting when the checker launches. |
| Notifications | On | Controls OneNX popups and boot alerts. Release checks continue while muted. |
| Notification duration | 3 s | 1 to 10 seconds in steps of one. Ultrahand controls delivery. |
| HOS update checks | On | Enables HOS lookups and HOS alerts. Off keeps the installed version visible and blocks manual HOS refresh. |

## Updating OneNX

Open **Options → Update OneNX**. Press **+** to refresh just OneNX. Press **A** to review an available release and **A** again to install it, or **B** to cancel. The main homebrew batch and selection mode exclude OneNX. The OneNX row reads the latest stable [GitHub release](https://github.com/000MiSi/OneNX/releases/latest). The Switch checks anonymously. If the repository is private or has no public release, Latest shows a dash. Install the SD package manually the first time. Later updates use the same confirmation, backups and SHA-256 checks as other projects. The installer only replaces OneNX.ovl, the boot checker, its boot flag and the notification icon. It preserves options. Restart after installation.

## Background checks

After a full boot, OneNX waits 15 seconds by default for startup tasks, then allows up to another minute for a network address. It checks release metadata only for projects detected on the card. It queues a separate Ultrahand notification with the project name and release version for each recognized update. Only the first card requests sound. For example, an alert could read **QuickNTP 1.6.0+r6 available**.

The checker exits after one pass. It never installs projects or reboots the console. Waking from sleep does not start a new check. If the console is offline, open OneNX after reconnecting. To see the most recent result, read `/config/onenx/boot.log`. To disable automatic checks, turn off **Check updates at boot** in Options. If a boot problem occurs, remove the `4200004F4E454E58` folder from the card using a computer.

The overlay can also run on its own. It checks all 16 projects. Fresh cached updates can trigger alerts just like network results. Failed refreshes, missing applications and already installed versions do not trigger homebrew alerts. The overlay has an embedded icon and a fallback chime. Boot alerts use Ultrahand's own sound pack and notification settings.

For a missing Hekate alert, highlight Hekate and press **+**. Check the Hekate line in `config/onenx/check.log` or `config/onenx/boot.log`. OneNX reads the version from `bootloader/update.bin`. It cannot infer the version of an external injector.

## GitHub requests

The checker and the overlay share release metadata in `/config/onenx/cache/`. Automatic checks reuse results for one hour. **Check again** can refresh entries after 20 minutes. These intervals help conserve the [GitHub REST API quota](https://docs.github.com/en/rest/using-the-rest-api/rate-limits-for-the-rest-api), which can be shared by devices on the same connection.

**An asterisk after Latest means that OneNX read the version from the cache.** For example, `1.0.4` came from the network and `1.0.4*` came from the SD card. This applies to HOS as well. A fresh cached release is eligible for installation. All rows can have an asterisk after you reopen the overlay.

If a refresh fails, OneNX can show a previous release up to seven days old. These stale rows are also marked with an asterisk. Press **A** on one to see the failure. Stale rows cannot trigger alerts or installations. If there is no usable cache, the row shows **Error**. GitHub rate limits are respected by both processes. Check the header or logs for the reason. Local version detection always runs again.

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

## Finish an installation

The overlay focuses **Done** after a successful operation. When updating a running Atmosphère installation, OneNX stages `atmosphere/package3.ultra` and `atmosphere/stratosphere.romfs.ultra`. **Done** launches the Ultrahand updater through the reboot path. The current files stay in place until the updater runs. If necessary, OneNX extracts the updater from the verified Ultrahand `sdout.zip`. You can remove a legacy OneNX package after all pending updates are complete.

On Erista, OneNX uses the Atmosphère reboot service. Revised, Lite and OLED consoles require a working Hekate reboot path. OneNX uses a temporary `bootloader/ini/0000-OneNX.ini` entry. It refuses to guess the boot target if secondary-list autoboot is enabled, an earlier entry exists or the directory has more than seven other entries. The checker or the next overlay launch removes the exact temporary entry after the staged files disappear. If reboot setup fails, inspect the pending files and your boot configuration. Reopen OneNX to retry. Hardware verification is pending.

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

**HOS Version** shows the running version in blue. A newer release appears in red. Both boot and overlay alerts include the version and a reminder to check compatibility before updating. OneNX reads the stable release tag from [THZoria/NX_Firmware](https://github.com/THZoria/NX_Firmware/releases/latest). If GitHub is unavailable, rate-limited or returns an invalid tag, OneNX tries Nintendo Support in the US and Japan. The result is cached for one hour. A trailing `*` marks a cached number. If you see `?`, look for HOS in `config/onenx/check.log` or `config/onenx/boot.log`. OneNX never downloads, distributes or installs firmware files.

A newer HOS triggers a notification when both HOS checks and notifications are enabled. The main list stays open. Press A on HOS Version to read the compatibility guide. Wait until Atmosphère, Hekate, Horizon OC, MissionControl and every homebrew you use support that release. A breaking ABI change in libnx or Atmosphère may require updated builds of every affected `.ovl` and `.nro`. OneNX has no compatibility database. The latest release of a project does not guarantee support for a new HOS.

## Language

The overlay and boot notifications use English in this release. Previous language files can stay on the card. The source archive retains the translation code and templates for future development.

## emuMMC Overclocking

**Back up your SD card and emuMMC on a computer first.** An unstable card clock can cause boot failures or data loss. Check the [author's build guide](https://github.com/dominatorul/emummc-overclocking#which-build) and firmware support before installing. OneNX cannot test your card's DDR support. Keep the external backup until you have tested the card.

The selector displays **Check SD compatibility and stability** as a reminder. Choose DDR166, DDR200, DDR250, SDR142, SDR166, SDR204 or SDR250 when available. Press **A** on a build and **A** again to confirm inside the selector. **B** cancels the prompt. Press **B** again to leave. In selection mode, confirmation adds the build to the batch. Automatic batches reuse the detected variant only if it exists in the latest release.

The ZIP supplies `atmosphere/emummc.kip`, `bootloader/sys/emummc.kipm` and `switch/sdbench.nro`. OneNX saves the existing non-OC Hekate module at `config/onenx/stock/emummc.kipm` when present. Switching OC builds preserves that copy. Updating Hekate through OneNX while OC is active refreshes the saved module. New backups include a SHA-256 checksum. Older copies without a checksum receive basic file checks only.

With OC installed, open the selector outside selection mode and confirm **Restore Hekate original**. This performs the same removal as **X Delete** and works offline. It restores the saved module and removes the OC KIP and SDBench. Your emuMMC partition stays intact. If the required backup is missing or fails validation, reinstall Hekate through OneNX and retry.

## Supported projects

| Project | Release source | Files managed |
| --- | --- | --- |
| Atmosphère | [Atmosphere-NX/Atmosphere](https://github.com/Atmosphere-NX/Atmosphere/releases/latest) | Stable ZIP and `bootloader/payloads/fusee.bin`. Preserves active configuration and `atmosphere/reboot_payload.bin`. |
| Hekate | [CTCaer/hekate](https://github.com/CTCaer/hekate/releases/latest) | Standard Nyx ZIP, including `bootloader/update.bin`, system files and icons. Preserves `hekate_ipl.ini`. |
| Horizon OC | [Horizon-OC/Horizon-OC](https://github.com/Horizon-OC/Horizon-OC/releases/latest) | `dist_ext.zip` including the OC module, overlay, `hoc.kip`, `exosphere.bin`, Benchmark Toolbox and all three boot files described below. Skips bundled Status Monitor. |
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
| emuMMC OC | [dominatorul/emummc-overclocking](https://github.com/dominatorul/emummc-overclocking/releases/latest) | Selected DDR or SDR variant and SDBench |
| OneNX | [000MiSi/OneNX](https://github.com/000MiSi/OneNX/releases/latest) | Versioned SD package |

## Boot files and shared paths

Review the release notes for your CFW, firmware version and modules. OneNX does not resolve dependencies or check compatibility between projects. Horizon OC may replace custom settings embedded in `hoc.kip` or `exosphere.bin`, including during a reinstall.

**Horizon OC replaces `/payload.bin`, `/bootloader/update.bin` and `/bootloader/sys/nyx.bin`.** When Hekate and Horizon OC are selected together, the overlapping files come from Horizon OC. Installing Hekate separately later can replace its two shared files. The Hekate row reads the version from the actual `update.bin`.

**Install latest versions** filters projects. An eligible project's ZIP can still add files that belong to that distribution. For example, Horizon OC installs its extended boot files and Benchmark Toolbox. Updating Horizon OC alone leaves Status Monitor untouched. Ultrahand can replace customized files that use the same paths as its stock themes and sounds. Back up these files first.

Review external injectors, custom reboot payloads and other copies of fusee before restarting. OneNX leaves external injectors, NAND and system firmware untouched. Restart with **Done** after changes to CFW or modules.

## Backups and recovery

OneNX downloads files over HTTPS and checks each file against the size and SHA-256 digest published by GitHub. This depends on the integrity of the upstream repository. The overlay checks paths, archive contents and versions before replacing any installed file. Leave enough free space for downloads, staging and backups.

Each installation batch has a folder under `/config/onenx/backups/`. Its `plan.txt` lists paths relative to the card root. Entries marked `old` had a previous file. Entries marked `new` were absent. Entries marked `deferred` are copies of active Atmosphère originals kept for recovery. The `old/` directory holds replaced originals and `stage/` holds temporary files. Backups remain until you remove them.

If a replacement fails, OneNX attempts to undo the changes. Check `/config/onenx/last-error.txt` for the failed rename, path, error code and batch directory. Power loss or card failure can interrupt recovery. A remaining `/config/onenx/PENDING` or legacy `/config/switch-aio/PENDING` file blocks new installations. Use the matching directory for recovery.

For interrupted deletion, a journal beginning with `DELETE` maps numbered entries under `config/onenx/removing/` to original paths. Stop and copy the card to a computer before changing anything. Use the map to restore remaining files if necessary, including the original boot INI. If purging already began, some files may be gone. A `RESTORE` entry describes the stock Hekate module. Check both boot paths and the affected projects before clearing the journal.

For interrupted installations, follow these steps.

1. Power off the console and copy the card to a computer.
2. Read `PENDING` to find the affected batch. Open its `plan.txt`.
3. Copy the files present under `old/` back to their original paths. For `new` entries, remove only files you can confirm this batch added. Use your external backup if a required original is missing.
4. Verify the restored files before removing `PENDING`. Keep your backups until the console boots normally.

## Troubleshooting

- **Low memory - try again** — Close OneNX, save and close the running game, then try again. OneNX checks for a contiguous display buffer at startup. If that check fails, it returns to the launcher. Avoid raising the loader allocation on a console that already has little system memory available.

- **Check Ultrahand and retry** — Check your connection, run another release check and verify that the Ultrahand row has a valid release.
- **Restart needed** — Complete the pending update using the steps above. If you see `PENDING` on the SD card, follow the recovery instructions first. Avoid running the updater with an incomplete pair of staged files.
- **Not enough SD space** — Free space on the card. Keep a separate copy of the most recent known-good backup.

- **GitHub limit** — Wait for the displayed number of minutes. Reopening OneNX will reuse the same deadline.
- **GitHub denied access (403)** — GitHub denied the request without a quota indication. Check access to the release on your network.
- **SD cache write failed** — The check obtained data but could not save it. Inspect the free space and write access under `/config/onenx/cache/`. Boot and foreground checks can run independently.
- **Error next to emuMMC OC** — Press **A** to see why the release could not be read. Check the emuMMC OC line in `check.log` after the next check. A missing cache entry is fetched as long as network access and quota allow it.
- **No boot notifications** — Check `boot.log`, the startup flag, the icon path and Ultrahand's notification settings. An unchanged or unidentified local version does not generate an alert.
- **TLS error** — Check network access and the console clock. Certificate verification remains enabled.
- **Unsupported release** — The release may use a new package layout, version format or asset name, or lack a SHA-256 digest.
- **Unexpected installed version** — Check for renamed files or a partial installation. Detection uses one primary file per project. Reinstalling a known release can restore other managed files.

## Credits and license

OneNX was created by **MiSi**. See [Credits](CREDITS.md) for all 16 projects, libraries and tools. OneNX is licensed under [GPL-2.0-only](LICENSE). It uses [libultrahand](https://github.com/ppkantorski/libultrahand) by ppkantorski, based on libtesla by WerWolv. See the [development guide](DEVELOPMENT.md) for the exact revision and third-party notices. The homebrew projects listed above are downloaded from their respective authors.
