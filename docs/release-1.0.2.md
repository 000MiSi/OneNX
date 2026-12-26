**OneNX 1.0.2 improves compatibility with upstream package changes.**

- Recognize common SD wrapper folders and ignore top-level documentation when extracting ZIP packages.
- Install Horizon OC and emuMMC OC even when their optional benchmark utilities are distributed separately.
- Report missing files, incompatible versions, unexpected paths and incomplete boot sets separately. Press **+** to refresh a cached release if its download has changed.
- Keep the existing SHA-256, destination, module and boot checks. OneNX stops before applying the batch if a required component is missing.

A daily [catalog check](https://github.com/000MiSi/OneNX/actions/workflows/catalog.yml) tests the latest stable releases against temporary SD directories. It never publishes an update or changes your console.

Open **Options → Update OneNX**, press **+**, confirm with **A** and restart. For manual installation, extract **OneNX-v1.0.2-SD.zip** and merge the three folders into the microSD root.
