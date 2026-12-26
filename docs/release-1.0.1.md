**OneNX 1.0.1 fixes “Invalid files or version” when installing Horizon OC 2.7.0.**

Horizon OC now distributes Hocate separately. OneNX continues to use `dist_ext.zip`. Installing Horizon OC alone leaves your existing boot files and Status Monitor untouched when the archive omits Hocate. Selecting Hekate as well installs Hekate's own files.

Older archives containing the complete boot set remain supported. Partial boot sets are rejected before files on the card are replaced. SHA-256 and installed version checks remain in place.

Update OneNX from **Options → Update OneNX**, restart, then highlight **Horizon OC** and press **+** to refresh the release metadata before installing. For manual installation, merge the three folders from **OneNX-v1.0.1-SD.zip** into the microSD root and restart.
