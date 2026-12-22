# Building the release firmware

## Building in GitHub Actions

The release images are compiled by GitHub Actions, not on the maintainer's computer: start **Actions > Firmware build (manual)** (`.github/workflows/firmware-build.yml`, `workflow_dispatch` only, never on a push or a pull request). Only the owner of the repository can start it, and the commit must already be part of `main`.

- **Inputs:** `dry_run` (on by default: build and check only), `board` (empty = every `sdkconfig.board.<board>` file of the repository) and `ref` (`main` by default).
- **Raise the version in `eh3d.project.json` before the build.** The job looks for it inside every image and fails if it is not there. The same job fails if the sdkconfig of the build holds a secret; nothing secret is built into an image (the token, the network and the pins are settings of the node).
- **Container:** the official `espressif/idf:v5.5.5` image, pinned by its digest, with no cache of any kind. The build starts from a clean checkout, so no stale `sdkconfig` can get in.
- **Jobs:** `plan` (inputs, owner, commit in `main`), `build` (one job per board), `collect` (`SHA256SUMS`, `build-manifest.json` and a build-provenance attestation), `verify` (the artifact is checked as a stranger would check it), `draft` (only when `dry_run` is off: a draft release with the unsigned files, in its own job that waits for the approval of the owner in the `release` environment) and `notify`.
- **Files:** `<image>-<version>-<board>-app.bin` (the update from the panel) and `<image>-<version>-<board>-complete.bin` (flashed at address 0), in the artifact `firmware-<image>-<version>`. They are **not signed**: the signature is made on the maintainer's computer with the release key, which is never given to Actions.
- **When something fails:** the workflow writes the Job Summary and opens (or updates) an issue labelled `build-failed` that names the job, the step, the reason and the link of the run; a later good build closes it.
- **A build that never ends:** `build-watchdog.yml` runs every hour and opens an issue `build-stuck` (with the link and how to cancel it) when a run has been queued or running for more than `max_minutes` of `.github/build-watchdog.json` (120). It closes the issue when none is stuck; a scheduled workflow stops after 60 days without activity in the repository, so start it by hand once if it did.

The local build (`build.bat`, `build.sh` and the compiler script of the maintainer) stays for development and for flashing a board by cable.

## The room of the boot loader

On the ESP32-P4 the boot loader sits at `0x2000` and the partition table at `0x8000`, so the boot loader has `0x6000` bytes (24 KiB). The build that was measured (the dry run of the firmware build, ESP-IDF 5.5.5, default log level, with the rollback of a new image on) printed `Bootloader binary size 0x5d40 bytes. 0x2c0 bytes (3%) free.`: any new feature of the boot loader would not fit.

- **What is done:** the log level of the boot loader is `warning` (`CONFIG_BOOTLOADER_LOG_LEVEL_WARN` in `sdkconfig.defaults`), so the boot loader writes only warnings and errors to the serial line. This changes no address: the partition table, the two application slots and the settings partition stay where they are, and an update from the panel still works. The boot loader is written only by flashing through the cable (the update from the panel replaces the application, not the boot loader), so a board that is already in use keeps its old boot loader until it is flashed once.
- **The result:** the same build with this level printed `Bootloader binary size 0x5350 bytes. 0xcb0 bytes (13%) free.`, that is 3248 bytes of room instead of 704. The step "Build" of every firmware build prints that line, so a later change that eats the room shows up there.
- **If it is still not enough:** the partition table can be moved up (`CONFIG_PARTITION_TABLE_OFFSET`, for example `0x10000`, with every partition after it moved by the same amount). That is a change of layout: every board must be flashed once through the cable with the complete image (`...-complete.bin`) and the settings partition is not kept, so it is not done without the decision of the owner.
