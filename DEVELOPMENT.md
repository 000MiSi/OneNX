# Development guide

## Build the overlay

The source archive includes [libultrahand at 7572558](https://github.com/ppkantorski/libultrahand/tree/7572558d23537a983711b99686fe1f6f5782467c). No submodule checkout is required.

Use a devkitPro shell with `DEVKITPRO` set, the Switch development tools and the Switch ports of curl, zlib, minizip and mbedTLS. The tested toolchain uses devkitA64 r29.2, GCC 15.2, libnx 4.12.0, switch-curl 7.69.1, switch-zlib 1.3.1 with minizip, and switch-mbedtls 2.28.10. If minizip is packaged separately in your environment, install it as well.

Run these commands from the directory containing the Makefile.

```sh
make clean
make -j4 NPROC=4
python3 tests/check_ovl.py
```

The build produces `OneNX.ovl` and `boot/build/onenx-boot.nsp`. The complete SD layout is staged under `out/`. Use devkitPro tools including npdmtool, elf2nso and build_pfs0. The Python check reads the binary headers, app name, release version, English UI labels, exact embedded icon bytes, Status Monitor source and Ultrahand marker. It does not execute the overlay.

## Memory policy

Read the configured size from libultrahand. Never call its heap setter. The loader's setting is an upper bound. Calculate the free bytes from the actual libnx heap span, subtract the allocator arena and add its free chunks. Check contiguous framebuffer space before initialization. The 448 × 720 double buffer uses 768 aligned rows in RGBA4444 format. The startup probe includes 84 KiB for the NV transfer block and checks another 512 KiB of headroom.

| Profile | BSD transfer | ZIP and backup chunk | Release JSON limit | PCM cache | Playback limit | Minimum free before starting |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 4 MB | 28 KiB | 4 KiB | 32 KiB | 32 KiB | 64 KiB | 540 KiB |
| 6 MB | 52 KiB | 8 KiB | 48 KiB | 96 KiB | 96 KiB | 612 KiB |
| 8 MB | 100 KiB | 16 KiB | 64 KiB | 192 KiB | 160 KiB | 708 KiB |
| 10 MB | 196 KiB | 24 KiB | 96 KiB | 256 KiB | 192 KiB | 900 KiB |

The worker uses a 96 KiB stack and processes one release at a time. The admission thresholds include the socket transfer allocation, three times the metadata cap and 320 KiB of working headroom. The task can step down without changing the display profile. Cache parsing reuses the loaded string. The JSON parser rejects excessive structure. Requests and ZIP extraction have additional free-space checks. The installer shares one scratch buffer between extraction and active-file backup. It releases that buffer before building the recovery plan. After the recovery journal is active the installer finishes the commit or runs rollback.

These thresholds are engineering limits. They do not measure peak usage on a particular firmware. Desktop tests inject available-byte values and run real files through each profile. The host allocator is not constrained to the Switch's heap. Test on hardware with the intended firmware, loader, active sysmodules and sound pack before publishing a stable release.

## Notification icon

The build includes `assets/packed/onenx.bin` through devkitPro's bin2o rule. This is a 50 × 50 RGBA4444 image, with red and green in the first byte and blue and alpha in the second. It occupies 5,000 bytes. Ultrahand loads the separate 10,000-byte RGBA8888 copy at `config/ultrahand/assets/notifications/OneNX.rgba` when the overlay is closed.

To regenerate the bitmap from the supplied 1024 × 1024 transparent PNG, run `sh assets/build-icon.sh` with ImageMagick 7 and Perl installed. The script trims the outer margin, resizes the artwork and packs each channel to four bits. Rebuild the overlay after changing the asset. A normal build uses the included bitmap and needs neither tool.

## Run desktop tests

Use Linux with a C++20 compiler, Python 3, zlib and the development packages for libcurl, OpenSSL and minizip. The harness compiles the production detection, network and installation code with a desktop SHA-256 implementation. It writes to a temporary directory, never executes downloaded homebrew, and removes the simulated card on exit.

```sh
python3 tests/fixtures.py fixtures
sh tests/run.sh fixtures
```

Reuse the fixture directory for offline runs. Each run exercises all four profiles in separate simulated SD directories, tests profile fallback, checks the version colors and forces low memory before and after a download. The tests deliberately trigger a bad checksum, an unfinished transaction and failed file renames. Expected errors appear before the final OK message. The tests also check Y selection, inline confirmation, cancellation with marks preserved, legacy recovery markers, individual reinstalls, all fourteen projects in one reinstall, installed-only selection, simulated file locks on both protected Atmosphère files, boot file precedence, version comparisons, rollback and isolation of Status Monitor from Horizon OC.

For an end-to-end network check, run the following command separately.

```sh
sh tests/run.sh live
```

This runs the 4 MB transfer profile once to conserve the GitHub quota. It checks current releases, downloads the selected assets, installs them on a simulated card, downloads Status Monitor again and verifies the installed SHA-256 against ppkantorski's release. Both fixture downloads and live runs use the GitHub API and may encounter rate limits.

## Project layout

| File | Responsibility |
| --- | --- |
| `source/aio.hpp` | Ordered project catalog, stable IDs, release metadata and types |
| `source/core.cpp` | Local version detection, GitHub release parsing, eligibility and button labels |
| `source/main.cpp` | Single-screen Ultrahand UI, input handling, worker lifecycle, notifications and sound |
| `source/budget.hpp` | Heap accounting, admission thresholds and buffer limits |
| `source/versions.hpp` | Installed and latest version colors |
| `source/delete.cpp` | Allowlisted removal, Hekate INI editing, rollback and purge |
| `source/restart.cpp`, `source/rtc_r2p.cpp`, `source/ams_bpc.c` | Reboot guard, payload handoff and system reboot |
| `source/language.cpp`, `lang/` | Disabled translation implementation and source templates |
| `source/menu.hpp` | Row selection, review, confirmation and cancellation |
| `assets/` | Original OneNX artwork, conversion script and packed notification bitmap |
| `boot/start.cpp`, `boot/config.json` | One-pass libnx process, network wait and program metadata |
| `boot/alerts.cpp` | One JSON alert per available update with a single sound request |
| `source/storage.hpp`, `source/quota.hpp` | Bounded cache files, HTTP quota headers and retry timing |
| `source/sd.cpp` | Recovery markers and SHA-256 verification shared by both binaries |
| `source/network.cpp` | GitHub requests, HTTPS restrictions, download limits and cancellation |
| `source/install.cpp` | Archive allowlists, SHA-256, staging, backups and recovery journal |
| `tests/` | Fixture downloader, desktop tests and overlay format checks |

Version detection reads Atmosphère's `package3`, Hekate's `bootloader/update.bin`, Horizon OC's overlay, the SaltyNX core ELF, the embedded release build name in MissionControl's `exefs.nsp`, and the NACP display version for other overlays. MissionControl builds without a recognizable numeric version and master build suffix remain unidentified. Numeric versions and `+rN` revisions are supported.

To add a standalone overlay, append a unique ID, repository, asset name and SD path to `catalog` using the `Overlay` kind. Preserve existing IDs and update the index-based rules if you reorder projects. For ZIP packages add project-specific detection, extraction rules and required-file checks. Update fixtures, tests, release links and package paths when changing the catalog.

## Boot integration

The boot process is built separately with a fixed 768 KiB heap, a 128 KiB main stack and SD access. Its program ID is `4200004F4E454E58`. The boot target excludes the installer and the overlay framework. The installer remains in the interactive overlay. The checker uses the release parser, version checks and quota logic from the same source files.

Foreground checks write to `cache/` and boot checks to `cache/boot/`. Both read the newest valid metadata from either location and honor both retry deadlines. The processes walk the catalog from opposite ends to reduce overlapping requests. The obsolete 0.7.0 directory lock is ignored. A cache write failure is reported separately from HTTP and TLS failures.

A valid cache hit sets `cached`. A failed refresh that falls back to stored data also sets `stale` and keeps the failure reason. Only stale metadata is blocked on grounds of freshness. HOS has a separate one-hour cache. The checker skips missing projects and respects both recovery journals. File notifications use `OneNX-<catalog index>.notify` in Ultrahand's notification directory. Setting `live` to false allows delayed delivery. Only the first alert requests sound. The startup delay begins when an IP address is detected. Each eligible result is queued immediately. The desktop harness exercises notification JSON, cache hits, blocked stale entries, HTTP 403 and 429 handling, and persisted backoff. It cannot verify system startup or hardware service access.

## Protected files and shared boot assets

- For an active Atmosphère installation, keep the current `package3` and `stratosphere.romfs` in place, copy them into the backup and publish the verified replacements with a `.ultra` suffix. The overlay checks that the recovery journal is clear, both staged files exist and the updater payload is present. The [Ultrahand Updater](https://github.com/ppkantorski/Ultrahand-Updater) handles the final replacements outside the running OS. The desktop harness simulates that last step. It cannot verify the hardware reboot.
- If Hekate and Horizon OC share a batch, validate Hekate first. From Horizon OC 2.7.0 onward, an archive without Hocate leaves all Hekate files untouched. For a full legacy boot set, replace only the staged copies of `bootloader/update.bin` and `bootloader/sys/nyx.bin` with the extended Horizon OC versions before committing. Back up each destination once.
- A failed rename records its operation and path in `last-error.txt`. On Switch the report includes the libnx file system result. Record this file and the last visible progress phase when investigating a device-specific failure.

## HOS and emuMMC OC checks

Run `sh tests/run.sh hos-only` for a live metadata lookup followed by a cached lookup using simulated HOS 23.5.0. This test never requests release assets. The offline suite covers picker cancellation, separate selection and installation, a missing backup, a bad digest, a failed rename, legacy restoration and a missing active module.

The stock module and checksum are committed together. Restore uses the same removal journal as X Delete. A hash checks the saved bytes against the original copy. It cannot establish the provenance of a pre-existing SD file.

## Release checks

Translations are retained for future development. The default targets omit `ONENX_TRANSLATIONS`, use the English passthrough implementation and exclude language files from the SD archive. To revisit localization, enable this define in both targets, restore language packaging, regenerate the English template and embedded Spanish fallback with `python3 tests/languages.py` and adjust the English-only tests.

The regression suite leaves a 0.7.0 check lock on the simulated SD with fifteen expired entries and no emuMMC OC entry. It verifies all sixteen releases, a second pass without network calls, the separate boot cache, quota handling, SD write failures and the four loader settings.

The host suite exercises all seven emuMMC builds, preservation across Hekate updates, rollback after an INI edit, missing and protected targets, shared files, localized text, HOS metadata and reboot preconditions. On a test console, also check Minus during a notification, the highlighted Done action, cancellation, and the post-reboot removal of the temporary INI. Verify both Erista and Mariko paths separately. Desktop tests do not invoke system power services.

## Package a release

Set the release version in the Makefile, update the expected version in `tests/check_ovl.py` and review the README and changelog. With Python 3 and zip available, run the following commands.

```sh
make clean
make dist -j4 NPROC=4
python3 tests/check_ovl.py OneNX-v1.0.2-SD.zip
```

Before publishing, test on hardware with a backed-up card at each of the four loader settings. Verify the header, author and separate version colors. Check missing, newer, older, identical and stale versions, including selected rows. Check startup, controller navigation, the English footer and cached-version markers, notifications, sound, TLS and memory use. On a scrolled list, press Y, mark two projects with A and press Y again. Check the count. Press B to edit and B again to exit. Open a row and cancel with B. Confirm that the focus stays in place. Boot with two known older projects installed. Verify both names and versions, the icon, one alert sound and the checker exiting. Test offline boot, a second launch with warm caches and a disabled boot flag. Try a standalone overlay first. Verify that **Install latest versions** skips it after installation and that an explicit reinstall downloads a fresh copy. Review platform-specific boot files separately.

Keep build output, downloaded fixtures, and personal SD content out of the repository. Include the matching source and license notices with binary distributions.

## Third-party code

The Makefile is adapted from the libultrahand example. A marked change in `lib/libultrahand/libultra/source/audio.cpp` limits decoded audio and supplies a fallback chime if the notification clip is missing or exceeds its budget. Two further marked changes in `lib/libultrahand/libtesla/` support the main screen. The footer in `include/tesla.hpp` redraws the current A label and fits the Y and X action labels to the available width. The notification renderer in `source/tesla.cpp` uses the embedded bitmap for direct OneNX alerts and leaves file-based notifications alone. Preserve these changes when updating the library.

See [libultrahand's license](lib/libultrahand/LICENSE), [additional license](lib/libultrahand/SUB_LICENSE), [libtesla's license](lib/libultrahand/libtesla/LICENSE) and the original source headers for attribution and licensing terms.


## Typography

OneNX uses the same libultrahand ListItem renderer as ppkantorski’s QuickNTP, with the console's shared standard font and Nintendo button glyphs. Main actions use full-height rows. Project and build lists use compact rows. OneNX exposes the native value font size to VersionItem so both halves of a colored pair use the same size and baseline as standard values. No additional font is bundled.

## Game version tests

Run `g++ -std=c++20 -Isource tests/games.cpp -o /tmp/games-test && /tmp/games-test`. Optionally pass the path to versions.txt as the first argument. Test on hardware with an archived game, an inserted card, installed patches and at least nine games. Verify the NS service permissions of the active overlay loader and compare display versions against HOME. The host test checks the parser and numeric comparisons only.

## Publishing a OneNX update

Push the source tree to 000MiSi/OneNX. Create a public stable release with the tag matching APP_VERSION, for example `v1.0.2`. Attach the exact output from make dist, `OneNX-v1.0.2-SD.zip`, plus corresponding source. OneNX validates the GitHub asset URL, size and digest, and the staged NACP name and version. GitHub's automatic source archives are not installation packages.

For an offline test before publication, run these commands from the source directory after building.

```sh
python3 tests/self_release.py OneNX-v1.0.2-SD.zip self-test
sh tests/run.sh self-test
```

This simulates release metadata against the actual ZIP on four desktop profiles. On hardware, check notification timing, muted startup, HOS opt-out, restart, and Frosted Glass on and off in Ultrahand. A local fixture does not test GitHub availability.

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


## Catalog monitoring

The read-only catalog workflow runs daily at 06:17 UTC, on relevant pushes to main and on manual dispatch. The desktop suite downloads public release assets, checks their hashes and runs the installer with a temporary SD root. It does not execute the downloaded Switch binaries. Check the last project and assertion in the failed step. Network outages and GitHub rate limits can also fail the download step.

With the desktop dependencies installed, reproduce the checks from the repository root.

```sh
python3 tests/fixtures.py fixtures
sh tests/run.sh fixtures
python3 tests/layouts.py
sh tests/run.sh layouts
```

The installer accepts one consistent SD wrapper (`sd`, `sdcard`, `sdroot`, `sd-root`, `sdout`, `dist` or `dist_ext`) and an optional leading `./`. It validates original and normalized paths. The layout tests use modified copies of local fixtures with synthetic digests. These files are never published.
