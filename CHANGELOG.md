# Changelog

## 1.0.2 · Package compatibility

- Handle common SD wrappers, documentation and optional benchmark tools. Identify missing components and version mismatches.
- Run a read-only daily check against upstream packages in GitHub Actions.

## 1.0.1 · Horizon OC compatibility

- Support Horizon OC 2.7.0 without bundled Hocate. Preserve existing boot files and reject incomplete boot sets.

## 1.0.0 · First public release

**OneNX 1.0.0 is the first public release of an Ultrahand overlay for managing Nintendo Switch homebrew.**

Compare installed versions with stable upstream releases and install only the updates you need. **Install latest versions** skips missing projects and downgrades. For more control, select individual projects, reinstall a version or review a removal before confirming.

- Manage 15 homebrew projects, including Atmosphère, Hekate, Horizon OC, MissionControl and Ultrahand.
- Get named alerts for installed projects. The default check starts 15 seconds after the console gets a network address.
- View HOS compatibility reminders and check game versions locally. Both features are informational.
- Adjust startup checks, alerts and timing in **Options**. Future OneNX releases appear under **Options → Update OneNX**.
- Use Ultrahand's 4, 6, 8 or 10 MB overlay memory settings.

