# Changelog

## 0.8.0 · OneNX beta

- Moved OneNX checks and installation to Options. Homebrew batches now exclude OneNX.
- Fixed missing overlay alerts for updates such as Hekate when release metadata came from a valid cache. Recheck installed versions immediately before notification.
- Added the OneNX wordmark and a desktop screenshot of the menu preview to the README.

## 0.7.9 · OneNX beta

- Added persistent boot, HOS and notification options. Set the default delay to 15 seconds and the notification duration to 3 seconds.
- Follow Ultrahand Frosted Glass settings within the active memory profile.
- Added protected OneNX updates from 000MiSi/OneNX. Preserve user settings during installation.

## 0.7.8 · OneNX beta

- Renamed the main menu entry to Game Versions. The update list retains its Game Updates heading.
- Use the full row width for scrolling game names and show the two revisions underneath.
- Show the A button glyph on Check game updates. Keep + as a shortcut.

## 0.7.7 · OneNX beta

- Renamed the game section to Game Updates and filtered out titles without a newer patch before pagination.
- Show grey installed and green latest revisions. Press A for the installed display version.
- Fetch the version list on first use when missing. Allow a manual refresh even with no matches.

## 0.7.6 · OneNX beta

- Added Game Updated with local game names, display versions, paged browsing and optional patch comparisons using nx-versions.

## 0.7.5 · OneNX beta

- Show the supplied OneNX wordmark and version on the main screen. Keep contextual prompts and progress in the subtitle area.

## 0.7.4 · OneNX beta

- Keep the main screen open when HOS updates are available. Open the guide manually with A.
- Recheck SD presence before sending homebrew update alerts at boot and in the overlay.

## 0.7.3 · OneNX beta

- Press + on a project or HOS to refresh only that row.
- Show the installed HOS version in blue and a newer version in red. Include the version and a compatibility reminder in both alerts.
- Rename the batch action to Install latest versions and update the overlay subtitle.

## 0.7.2 · OneNX beta

- Renamed the system row to HOS Version. Added stable GitHub tag lookup, Nintendo fallback and source diagnostics.
- Reduced the initial boot delay from 40 to 30 seconds.
- Added an SD compatibility reminder, inline build confirmation and offline Hekate restoration to the emuMMC OC selector.
- Added SHA-256 checks for new Hekate module backups and retained legacy backup support.
- Matched libultrahand's standard action rows and shared the native value font size with colored version labels.

## 0.7.1 · OneNX beta

- Replaced the shared check lock with separate boot and overlay cache writers. A leftover lock no longer prevents a first lookup of emuMMC OC.
- Marked every cached Latest value with an asterisk, including HOS. Preserved installation eligibility for fresh cached data and the failure reason for stale rows.
- Separated cache write failures from network errors. Added per-project diagnostics and memory settings to the check logs.
- Restored English-only menus and boot alerts. Kept the translation engine and templates in the source archive.

## 0.7.0 · OneNX beta

- Added permanent single and multiple removal with explicit confirmation, protected boot components and a reversible staging step before purge.
- Added safe editing of Hekate boot entries when removing Horizon OC.
- Added the emuMMC Overclocking build selector and preserved the selected variant across Hekate updates.
- Added manual downgrade confirmation, selection marks, button glyphs, Y Install, X Delete and Minus to clear.
- Added Spanish, community language files and a read-only HOS compatibility alert.
- Moved the restart and Atmosphère updater handoff to Done in the overlay.

## 0.6.0 · OneNX beta

- Added 4, 6, 8 and 10 MB profiles, live heap checks and smaller buffers when memory is tight. Reduced the separate boot checker's static heap to 768 KiB.
- Reused one streaming buffer for archive extraction and backups. Checked memory before the recovery journal is written.
- Changed the header to **All In One Updater Overlay** and the installed-only action to **Install all available updates**.
- Highlighted a newer SD version in yellow and a missing installation in red. Available updates show the installed version in gray and the new version in green.
- Added project credits and third-party notices.

## 0.5.0 · OneNX beta

- Added a one-shot Atmosphère boot checker for installed projects. Each alert identifies the homebrew and available version. Only the first alert requests sound.
- Added ovl-sysmodules, QuickNTP, EdiZon-Overlay and sys-dock in that order.
- Added **Y Select** to the footer alongside **B Back** and **A OK**. Removed the test section.
- Shared cached metadata across launches and boot checks. Distinguish access denials from rate limits and honor retry headers. Expired fallback data is read-only.
- Merge all three folders from the SD release to enable automatic checks.

## 0.4.0 · OneNX beta

- Renamed the overlay, SD binary and Atmosphère finish package to OneNX. New backups live in `/config/onenx/`. Unresolved recovery markers from Switch AIO still block installations.
- Press **Y** to choose projects directly on the main list. **A** toggles a project and **Y** reviews the selection. Canceling a review preserves the marks.
- Confirm with **A** or cancel with **B** without leaving the list. The header and footer update in place.
- Renamed the installed-only batch action to **Get all available updates**.
- Embedded a transparent 50 × 50 OneNX notification icon. Use **Test notification and sound** to preview it.

## 0.3.0 · Beta

- Added MissionControl and NX-FanControl. Switched ReverseNX-RT to ppkantorski.
- Use only `dist_ext.zip` for Horizon OC and `sdout.zip` for Ultrahand. Horizon OC supplies the shared boot files in a combined batch. Status Monitor remains independent.
- Restricted **Update All** to recognized, installed projects with a newer release. Removed the preset interface and storage code. Files from previous versions are left untouched.
- Simplified confirmation to **Go Back** and either **Install** or **Reinstall**.
- Staged protected Atmosphère files for the Ultrahand updater. Added a hold-to-reboot package, space checks, progress reporting and rename diagnostics.

## 0.2.0 · Beta

- Reinstall the latest stable release from a project row, even when both version numbers match.
- Include current releases in a custom batch with **Reinstall current versions**. The option defaults to off and stays separate from saved presets.
- Compare both version numbers under **Installed / Latest**. Review each planned action before downloading.
- Use English throughout the overlay, including notifications, errors, prompts and shared footer labels. The launcher keeps its own language setting.
- Keep **Update All** and audible update alerts limited to newer releases.
- Add tests for individual and batch reinstalls, damaged files, preset selection and blocked downgrades.

## 0.1.0 · Beta

- Added checks for eight projects, individual and batch updates, five presets, notifications and sound.
- Added SHA-256 verification, staging, file backups and rollback on replacement errors.
- Kept Status Monitor independent from Horizon OC and sourced it from ppkantorski.
