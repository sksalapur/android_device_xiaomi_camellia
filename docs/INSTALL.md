# Install VoltageOS 6.4 (Android 17) on Xiaomi camellia

Redmi Note 10 5G / Redmi Note 10T 5G / POCO M3 Pro 5G

**Release:** VoltageOS 6.4 (Android 17, `cp2a`)  
**Build:** `voltage-6.4-camellia-20261217-0213-UNOFFICIAL`  
**Build date:** 17 December 2026  
**Security patch:** 1 December 2026  
**Tested device:** Redmi Note 10T 5G (India), `M2103K19I` / `camellia`

> **Important:** These instructions apply to the unofficial VoltageOS 6.4 build above. They are not the old LineageOS 24.0 installation instructions. Read the complete guide before flashing and stop if any command fails.

---

## Basic requirements and device status

1. Read all instructions before starting.
2. Install current `adb` and `fastboot` platform-tools on your computer.
3. Enable USB debugging if you need ADB while Android is running.
4. Confirm your exact model number in Settings or with the device label.

| Model | Device / market | SKU | VoltageOS 6.4 status |
|---|---|---|---|
| `M2103K19I` | Redmi Note 10T 5G (India) | `camellia` | **Tested** |
| `M2103K19C` | Redmi Note 10 5G (China) | `camellia` | Unverified |
| `M2103K19G` | Redmi Note 10 5G (Global) | `camellian` | Unverified |
| `M2103K19PI` | POCO M3 Pro 5G (India) | `camelliap` | Unverified |
| `M2103K19PG` | POCO M3 Pro 5G (Global) | `camellianp` | Unverified |

**Testing distinction:** `M2103K19I` is the device tested on this VoltageOS 6.4 release. `M2103K19C` was tested previously by upstream developer cristidclxvi on the upstream LineageOS device bring-up; that is not a VoltageOS 6.4 test. The other four variants listed as unverified have not been independently validated on this release. A unified build does not mean every SKU has been tested.

5. Your bootloader must already be unlocked. Unlocking is Xiaomi's own process and is outside this guide.
6. If you are coming from stock, confirm calls, SMS and mobile data work before flashing.
7. Back up all important data. Formatting data erases internal storage.
8. Remove accounts and take any steps needed to avoid Factory Reset Protection before formatting.

> **WARNING — unlocked bootloader:** This is an unofficial build signed with the `testkey`. **Never relock the bootloader while this ROM is installed.** Relocking can make the device unbootable. To relock, return to the complete matching stock fastboot ROM first.

---

## Required firmware

This release requires stock **MIUI 14 based on Android 13**, firmware version **V14.0.x / V14.0.6.0**, installed before flashing.

The vendor blobs used for this build are based on MIUI 14 firmware. Being on another custom ROM does not guarantee that the required firmware is present. If you are unsure which firmware is installed, return to the matching stock MIUI 14 firmware before continuing.

---

## Download and verify

Download the following files from the [VoltageOS 6.4 GitHub release](https://github.com/sksalapur/voltage_camellia/releases/tag/v6.4-20261217-0213):

- `voltage-6.4-camellia-20261217-0213-UNOFFICIAL.zip`
- `boot.img`
- `dtbo.img`
- `vbmeta.img`
- `vbmeta_system.img`
- `vbmeta_vendor.img`
- `SHA256SUMS.txt` and/or the ROM's `.sha256sum` file

Verify the downloaded files against the published SHA-256 checksums before flashing. Do not use images from a different build.

---

## Clean installation (fastboot + recovery sideload)

> **Recovery-as-boot:** This device has no separate recovery partition. Recovery is included inside `boot.img`; this release therefore does not provide a separate `recovery.img` or `vendor_boot.img`. Use the matching `boot.img` from this release.

1. Extract the downloaded images and ROM ZIP into a convenient directory on your computer.
2. Power off the phone and enter Fastboot mode (hold **Volume Down + Power**).
3. Connect the phone and confirm that it is detected:
   ```bash
   fastboot devices
   ```
4. Flash the release images in this exact order:
   ```bash
   fastboot flash dtbo dtbo.img
   fastboot flash vbmeta vbmeta.img
   fastboot flash vbmeta_system vbmeta_system.img
   fastboot flash vbmeta_vendor vbmeta_vendor.img
   fastboot flash boot boot.img
   fastboot reboot recovery
   ```
5. In VoltageOS Recovery, select **Factory Reset -> Format data / factory reset** and confirm. This erases internal storage and removes existing data encryption. Do not substitute `fastboot -w` for the recovery format.
6. Return to the recovery main menu and select **Apply update -> Apply from ADB**.
7. On the computer, sideload the ROM:
   ```bash
   adb sideload voltage-6.4-camellia-20261217-0213-UNOFFICIAL.zip
   ```
8. After the ROM finishes installing, recovery offers to reboot to recovery to install an add-on. Choose according to the Google Play option you want:

   - **No** — choose this for a clean Vanilla installation or when you plan to use **Sandboxed Google Play**. Boot Android, then install the GrapheneOS App Store and follow its Setup Wizard offer to install Sandboxed Google Play.
   - **Yes** — choose this only if you are immediately going to sideload **MindTheGapps for Android 17, ARM64**. After recovery reboots, select **Apply update -> Apply from ADB**, sideload the MindTheGapps package, and then select **Reboot system now**.

   **Never install Sandboxed Google Play and MindTheGapps together. Choose one approach only.** MindTheGapps must be installed before the first system boot.

9. If you do not install MindTheGapps, select **No**, then **Reboot system now**. The first boot can take several minutes.

> Recovery may show a package timestamp/downgrade warning during sideload. Follow the recovery prompt for the package you intentionally selected. If ADB reports a transfer percentage that stops before 100% but recovery reports successful installation, check the recovery result rather than relying only on the host-side percentage.

---

## APatch

The ROM ships with an unrooted kernel. If you choose to use APatch/KernelPatch, patch the **matching `boot.img` from this exact release**:

`4.14.357-openela-perf-g485492fa315c`

Do not patch a boot image from an earlier or different build. The matching image keeps the kernel and installed vendor modules aligned.

---

## Updating an existing installation

Updates are **manual only**. There is no OTA JSON or OTA updater support for this build.

For a later compatible build, follow that build's release-specific instructions and sideload its ROM package from recovery. Do not assume that images or add-ons from this release are suitable for another build. Back up important data before updating.

---

## Hardware and known behaviour

### NFC by SKU

| SKU | Models | NFC hardware | VoltageOS 6.4 status |
|---|---|---|---|
| `camellia` | China Redmi Note 10 5G / India Redmi Note 10T 5G | **Not fitted** | Tested device is the Indian `M2103K19I`; NFC absence is expected |
| `camelliap` | India POCO M3 Pro 5G | **Not fitted** | Unverified |
| `camellian` | Global Redmi Note 10 5G | Fitted | Unverified; NFC not tested on Android 17 |
| `camellianp` | Global POCO M3 Pro 5G | Fitted | Unverified; NFC not tested on Android 17 |

NFC being absent on the Chinese/Indian `camellia` and Indian `camelliap` hardware is not a ROM bug. Although global `camellian` and `camellianp` devices have NFC hardware, global NFC has not been tested on VoltageOS 6.4.

### Known issue

- **DT2W immediately after DT2S:** Double-tap-to-wake may not register immediately after double-tap-to-sleep. Wait approximately **0.6 seconds** after the screen turns off before attempting DT2W.

### Testing scope

The tested-device and unverified-device status above applies to VoltageOS 6.4 specifically. FM Radio and global-variant NFC have not been tested on this Android 17 release. MIUI Camera has been verified on `M2103K19I`; do not assume it has been independently verified on `camelliap` or `camellianp`.

---

## Recovery controls

VoltageOS Recovery may require the hardware keys: use **Volume Up/Down** to move and **Power** to select. Recovery is part of `boot.img`, as explained above.

---

## Credits and upstream history

This guide accompanies the VoltageOS 6.4 port. The device tree and kernel repositories retain their upstream commit history and original author metadata. Please see the [manifest repository](https://github.com/sksalapur/voltage_camellia) for the full developer credits and repository map, and the [device tree](https://github.com/sksalapur/android_device_xiaomi_camellia/tree/voltage-17) and [kernel source](https://github.com/sksalapur/android_kernel_xiaomi_camellia/tree/voltage-17) for commit-level attribution.
