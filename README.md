# Xiaomi Redmi Note 10 5G / Redmi Note 10T 5G / POCO M3 Pro 5G (`camellia`) — VoltageOS 17

Device configuration for the MediaTek MT6833 (`camellia`) family on **VoltageOS 17** (`voltage-17`, Android 17 / `cp2a`), forked from [cristidclxvi/android_device_xiaomi_camellia](https://github.com/cristidclxvi/android_device_xiaomi_camellia) (`lineage-24.0`).

```
#
# Copyright (C) 2026 The LineageOS Project
# Copyright (C) 2026 cristidclxvi
# Copyright (C) 2026 sksalapur
#
# SPDX-License-Identifier: Apache-2.0
#
```

---

## Specifications

| Component | Specification |
|---|---|
| SoC | MediaTek MT6833 Dimensity 700 |
| CPU | 2x 2.2 GHz Cortex-A76 + 6x 2.0 GHz Cortex-A55 |
| GPU | Mali-G57 MC2 |
| Memory | 4 / 6 / 8 GB LPDDR4X |
| Storage | 64 / 128 GB UFS 2.2 + microSD |
| Display | 6.5" 1080x2400 IPS LCD, 90 Hz |
| Battery | 5000 mAh (18 W USB-C PD / fast charge) |
| Rear Camera | 48 MP wide + 2 MP depth + 2 MP macro |
| Front Camera | 8 MP |
| Shipped OS | Android 11, MIUI 12 (vendor blobs: MIUI 14 `V14.0.6.0.TKSMIXM`) |

---

## Models Covered

| Model | Market Name | SKU (`ro.boot.product.hardware.sku`) |
|---|---|---|
| M2103K19C | Redmi Note 10 5G | `camellia` |
| M2103K19I | Redmi Note 10T 5G | `camellia` |
| M2103K19G | Redmi Note 10 5G | `camellian` |
| M2103K19PI | POCO M3 Pro 5G | `camelliap` |
| M2103K19PG | POCO M3 Pro 5G | `camellianp` |

One unified build supports all five models. Touchscreen drivers (`NT36672C` / `FT8722`), fingerprint HALs, backlight ICs, display panels, NFC gating (`camellian`/`camellianp`), and camera modules are detected at runtime.

---

## Key Highlights *(Included Since Initial Release)*

Core device features built into every release on this branch:

- **MIUI 14 Camera (`MiuiCamera`) + `Aperture`** — full stock camera integration (`48 MP`, front, macro, portrait, `120 fps` `HSR_120`) alongside `Aperture` (`ApertureOverlayCamellia`).
- **Prebuilt `MiRemote`** — working IR blaster app pre-installed for Android 17.
- **5G NR Standalone (SA) Support (`mtk_5g_sa`)** — boot-time `AT+E5GOPT=7` + `config_telephony5gStandalone=true` (verified live on Jio True5G NR SA Band 78) plus `config_hotswapCapable=true`.
- **Touchscreen Support in AOSP / VoltageOS Recovery** — Novatek `NT36672C`/`NT36672D` & FocalTech `FT8722` recovery touch (`c4f935356` on `FLUX` 6.6 with 5 touch firmwares; `c88153013f53` on 4.14) plus the `minui` DRM null-guard fix (`85bcd136` in `bootable/recovery`).
- **Widevine L1 (`SVP_ON_MTEE`) Hardware Playback + Live Blur (`FLUX 6.6 v1.3`)** — end-to-end hardware secure decode (`c2.mtk.avc.decoder.secure`, `c2.mtk.vp9.decoder.secure`) and protected overlay display on MIUI 14 firmware (`V14.0.6.0.TKSMIXM`), including screen-lock/unlock survival (`e7a5ce910` legacy `0xC20002B0` secure bank SMC + `mtee_m4u_pm_get()`). Paired with `ro.surface_flinger.protected_contents=true`, `ueventd.mtk.rc` (`0660 system system` on `/dev/dma_heap/mtk_{svp,prot}_region*`), the 4-file `mProtectedTextureCache` + `frameNumber` reuse patch (`v5`) in `frameworks/native` (`AutoBackendTexture.{h,cpp}`, `SkiaRenderEngine.{h,cpp}`), and `EXPENSIVE_RENDERING` `GPUBoostFreq` in `configs/powerhint.json` for flash-free live `KawaseDualFilterV2` blur over DRM video (Quick Settings, Volume slider, and PiP).

---

## VoltageOS 17 Additions (`sksalapur`)

On top of `cristidclxvi`'s `lineage-24.0` bring-up, this branch (`voltage-17`) adds:

- **VoltageOS 17 (`cp2a`) Adaptation:**
  - Switched product definitions (`voltage_camellia`, `AndroidProducts.mk`, `vendor/voltage` SELinux `libion` / `perfmgr` paths), dropped `LineageSDKOverlayCamellia`, and configured `SettingsOverlayCamellia` (`Unofficial by sksalapur`).
- **5G NR Standalone (SA) Fix (`5g_init/` & RRO):**
  - Added `<bool name="config_telephony5gStandalone">true</bool>` in `FrameworksResOverlayCamellia`.
  - Added `mtk_5g_sa` boot helper (`5g_init/`, SELinux `mtk_5g_sa.te` & `file_contexts`) querying/setting `AT+E5GOPT=7` at boot so Jio True5G / NR SA attaches reliably without manual `*#*#4636#*#*` toggles.
- **SIM Hot-Swap Support:**
  - Enabled `<bool name="config_hotswapCapable">true</bool>` in `FrameworksResOverlayCamellia` so inserting a SIM tray does not trigger a spurious reboot prompt.
- **Quick Settings Blur, SurfaceFlinger & PowerHAL Tuning (`system.prop`, `vendor.prop`, `configs/powerhint.json`):**
  - Tuned `RenderEngine` blur for the dual-core Mali-G57 MC2 (`persist.debug.renderengine.blur_low_end=true`, `blur_input_scale=0.125`, `blur_max_passes=2`).
  - Disabled GPU/SurfaceFlinger backpressure stalls (`debug.sf.disable_backpressure=1`, `debug.sf.enable_gl_backpressure=0`) and tuned 90 Hz `SurfaceFlinger` vsync phase offsets (`-2500000` SF / `-4000000` App).
  - Removed `EndHint INTERACTION` from `EXPENSIVE_RENDERING` in `configs/powerhint.json` so touch/interaction boosts are not cancelled during blur rendering.
- **Prebuilt ConsumerIR App (`MiRemote`):**
  - Included unprivileged prebuilt `MiRemote` (`prebuilt/apps/MiRemote/`) because Play Store marks older MIUI IR apps incompatible on Android 17.
- **MIUI 14 Camera + Aperture Dual Support:**
  - Integrated [android_device_xiaomi_miuicamera-camellia](https://github.com/sksalapur/android_device_xiaomi_miuicamera-camellia) (`MiuiCamera` APK + JNI/ISPHAL fixes) alongside LineageOS `Aperture` (with `ApertureOverlayCamellia` unlocking macro/auxiliary lenses).
- **Kernel & Recovery Additions (`sksalapur/kernel_xiaomi_mt6833` — `FLUX` 6.6, plus legacy 4.14 fallback & `bootable/recovery`):**
  - Integrated **`FLUX` 6.6** (`6.6.30-Flux`, `FLUX v1.1`, `TARGET_FORCE_PREBUILT_KERNEL` from `prebuilt/flux-6.6/` when staged, falling back cleanly to 4.14 otherwise): Linux 6.6 **EEVDF** scheduler + `HZ=300`, **Mali Valhall `r49p1`** (up from `r32p1`), **MGLRU** + `lz4`/`zstd` multi-comp ZRAM (`init.mt6833.power.rc`, `vendor.prop`), **`BBR`/`FQ`/`CAKE`** + WireGuard, `sugov_ext`/`scheduler`/`powerhal_cpu_ctrl`/`mtk_ioctl_powerhal` (`279` ramdisk modules incl. `mtk_u_ether`/`mtk_usb_f_rndis`/`ccci_fsm_scp` + 5 touch firmwares), MT6833 legacy-ATF `dvfsrc-helper` fix (`0` `fd: -1` errors), `fast_charge` (gating QC2 `9V ↔ 5V`) & `battery-manager/power_supply/battery/charge_enabled` true bypass (`sysfs_charge_control`), `host-suspend-disable;` OTG USB fix, AAL content-dimming fix, `LTO_NONE=y` + `SLAB_FREELIST_HARDENED=n` + `NR_CPUS=8` + Option A debug trim, and `/proc/perfmgr_powerhal` SELinux + `allowxperm` rules for `AdpfMtkBridge`.
  - **Governor A/B Benchmark & Init Cleanup (`init.mt6833.power.rc`, `init.mt6833.rc`):**
    - Removed dead 4.14 `/proc/perfmgr/boost_ctrl/*`, `eas/enable`, and `sched_migration_cost_ns` writes, fixed `policy4 → policy6` permissions, and locked **`schedutil`** after a 2-pass reverse-order A/B benchmark vs. `sugov_ext` (`schedutil` won: SystemUI jank **`6.16%` vs `7.89%`**, p90 **`22.0` vs `30.5 ms`**, p99 **`49.5` vs `67.0 ms`**, slow draw **`20` vs `31`**; `cpufreq_sugov_ext.ko` remains bundled for optional switching).
  - **Linux 6.6 Device-Tree Polish & ADPF Activation (`237d0b4` → `6e292ac`):**
    - Added `ADPF_DEFAULT` `AdpfConfig` to `configs/powerhint.json` and granted `hal_power_default` `mlstrustedsubject`, `sys_nice`, and `process setsched` (`appdomain`, `system_server`, `surfaceflinger`) so `sched_setattr` `uclamp` boosting works under SELinux MLS (`0` `EPERM`/`EACCES`).
    - Overrode `task_profiles_30.json` with system `task_profiles.json` on `FLUX` 6.6 (so processes join `/dev/cpuctl/*` instead of missing `/dev/stune/*`, restoring live `top-app/cpu.uclamp.min` `40.00 ↔ 0.00` boosting) and removed dead `/dev/stune` writes from `init.mt6833.power.rc`.
    - Added `battery-manager/power_supply/battery charge_enabled 0664 system system` in `ueventd.mtk.rc` (`0` `LineageHealth` errors) and labeled 6.6 `mt6360-chg.1.auto/power_supply` (`sysfs_batteryinfo`, `0` `hal_health_default` AVCs) + `11e01000.i2c` wakeup nodes (`sysfs_wakeup`) in `genfs_contexts`.
  - **Verified `FLUX v1.1` (`v6.4-20261223-1654`, `6.6.30-Flux-v1.1-gfb59084c4438`, `Enforcing`):** `Image` `31M → 29M` (`29,669,888 B`), SystemUI jank **`15.75% → 5.19%`** (legacy `36.42% → 14.99%`), p50 **`14 → 10 ms`**, p95 **`57 → 34 ms`**, GPU `4950ms` stalls **`102 → 52`** (`18` post-flash), Settings cold launch avg **`453 ms`** (vs `497 ms`), exact KTD3136 backlight (`569 → 0x2c6`, `1024 → 0x2e6`, `2047 → 0x7ff`), fixed `0–255` auto-brightness curve (`FrameworksResOverlayCamellia`, no longer clamped to `100%` at `8 lux`), live USB RNDIS tethering (`0%` loss), live QC2 `9V` (`ac/VOLTAGE_MAX=9000000`, `fast_charge=0` drops `9.05V → 4.86V`), true bypass (`-3.6 mA`), `CHARGE_FULL=4.90 Ah`, `s2idle` deep sleep (`~0.23–0.34%/hr` idle drain), OTG fan + sleep USB fix (`host-suspend-disable;`), GitHub-hosted OTA updates (`Updater` + `UpdaterOverlayCamellia`), default `0.6x` animations (`SettingsProviderOverlayCamellia` + `CamelliaDefaults`), default `GrapheneOS Apple proxy` (`network_location=2`), dead `init` & FP `dontaudit` cleanup, recovery + touch verified, `0` crashes/ANRs/AVCs. See [`sksalapur/kernel_xiaomi_mt6833`](https://github.com/sksalapur/kernel_xiaomi_mt6833) for full plain-English 4.14 vs. 6.6 comparison and root instructions.
  - Bundled `fastbootd` + `android.hardware.fastboot-service.example_recovery` in recovery-as-boot `boot.img` so `adb reboot fastboot` works safely.
  - Enabled recovery touchscreen support for Novatek/FocalTech panels and fixed `minui` DRM connector/CRTC handling in `bootable/recovery`.

---

## Verified Status (`M2103K19I` / VoltageOS 17)

| Feature | Status | Notes |
|---|---|---|
| Boot, `Enforcing` SELinux | Works | Verified on slot A/B with VoltageOS recovery |
| 5G NR SA / NSA, LTE, VoLTE (`IMS`) | Works | Verified live on Jio True5G NR SA (`ccmni0` `NrQos`) & SIM slot switching |
| Wi-Fi 2.4/5 GHz & Hotspot | Works | Single-band repeater channel sharing active |
| Bluetooth & LHDC V5 | Works | Verified LHDC V5 negotiation |
| GPS / GNSS | Works | Network-assisted location & GNSS lock |
| Cameras (`MiuiCamera` & `Aperture`) | Works | 48MP/main, front, macro, 120fps slow-mo (`HSR_120`), 0 AVC denials |
| Audio (Speaker, 3.5mm jack, BT) | Works | Mono loudspeaker (`LINEOUT L`), matches stock |
| Fingerprint, Sensors, Auto-brightness | Works | Side capacitive FPS, hardware sensors (`type 75` crash patched) |
| IR Blaster (`MiRemote`) | Works | `consumerir` HAL + prebuilt `/product/app/MiRemote` |
| 90 Hz / 60 Hz Display, HBM, Charging | Works | 18W USB-C PD verified |
| FM Radio, NFC (`camellian`/`camellianp`) | Untested on 17 (`M2103K19I`) | Expected working from `lineage-24.0` parity (NFC hardware absent on `camellia`) |

### Minor Known Behaviors
- **Quick Settings Blur Frame Rate over Widevine L1 Video (~52–73 fps with `v5` + `GPUBoostFreq`):** Live `KawaseDualFilterV2` blur over active Widevine L1 DRM video works with zero flashes (`v5` + `EXPENSIVE_RENDERING` `GPUBoostFreq` improves from `~19–24 fps` unpatched → `~45 fps` `v3` → `~48–54 fps` `v5` stock GPU → **`~52–73 fps`, `~63 fps` avg** with `955 MHz` boost; normal non-DRM QS stays 90 fps and normal overlay-only DRM playback stays at `390 MHz`). The theoretical ceiling during active 24 fps DRM playback is `~71 fps` because closed-source `libgpu_aux.so` / `bltStream2.invalidate()` (`~5.45 ms`) still converts each new 24 fps video frame.
- **Double-Tap-to-Wake right after Double-Tap-to-Sleep:** Waiting ~0.6 s after the screen goes off allows DT2W to trigger reliably; tapping within the first ~0.55 s lands inside Android's 400 ms `ColorFade` screen-off transition + panel `120 ms` sleep + `nvt_ts_tp_suspend()` (`0x13`) settle window before wakeup gestures arm.

---

## Building

Save the local manifest as `.repo/local_manifests/camellia.xml` inside a VoltageOS `17` tree (see the [voltage_camellia](https://github.com/sksalapur/voltage_camellia) manifest repository for full copy-paste setup, platform fork summary, and pre-built `camellia.xml`):

```bash
source build/envsetup.sh
lunch voltage_camellia-cp2a-userdebug
mka bacon
```

> **Note on proprietary repos:** `proprietary_vendor_xiaomi_camellia` (extracted from `V14.0.6.0.TKSMIXM`) and `proprietary_vendor_xiaomi_miuicamera-camellia` (extracted from `V14.0.6.0.TKSINXM`) are kept private on GitHub. Extract blobs from stock MIUI 14 using `./extract-files.py` in `device/xiaomi/camellia` and `device/xiaomi/miuicamera-camellia` if you do not have access.

For deep hardware/kernel/bring-up notes, see [docs/NOTES.md](docs/NOTES.md), [docs/INSTALL.md](docs/INSTALL.md), and [patches/README.md](patches/README.md).

---

## Forked & Companion Repositories (`sksalapur`)

| Path | Repository | Branch |
|---|---|---|
| Manifest & Release Hub | [sksalapur/voltage_camellia](https://github.com/sksalapur/voltage_camellia) | `voltage-17` |
| `device/xiaomi/camellia` | [sksalapur/android_device_xiaomi_camellia](https://github.com/sksalapur/android_device_xiaomi_camellia) | `voltage-17` |
| `device/xiaomi/miuicamera-camellia` | [sksalapur/android_device_xiaomi_miuicamera-camellia](https://github.com/sksalapur/android_device_xiaomi_miuicamera-camellia) | `voltage-17` |
| `kernel_camellia_6.6` *(prebuilt `FLUX` 6.6)* | [sksalapur/kernel_xiaomi_mt6833](https://github.com/sksalapur/kernel_xiaomi_mt6833) | `camellia-6.6` |
| `kernel/xiaomi/camellia` | [sksalapur/android_kernel_xiaomi_camellia](https://github.com/sksalapur/android_kernel_xiaomi_camellia) | `voltage-17` |
| `kernel/xiaomi/vendor` | [sksalapur/android_kernel_modules_xiaomi_camellia](https://github.com/sksalapur/android_kernel_modules_xiaomi_camellia) | `voltage-17` |
| `vendor/mediatek/ims` | [sksalapur/android_vendor_mediatek_ims](https://github.com/sksalapur/android_vendor_mediatek_ims) | `voltage-17` |
| `device/mediatek/sepolicy_vndr` | [sksalapur/android_device_mediatek_sepolicy_vndr](https://github.com/sksalapur/android_device_mediatek_sepolicy_vndr) | `voltage-17` |
| `vendor/voltage` | [sksalapur/vendor_voltage](https://github.com/sksalapur/vendor_voltage) | `voltage-17` |
| `bootable/recovery` | [sksalapur/bootable_recovery](https://github.com/sksalapur/bootable_recovery) | `voltage-17` |
| `frameworks/av` | [sksalapur/frameworks_av](https://github.com/sksalapur/frameworks_av) | `voltage-17` |
| `hardware/interfaces` | [sksalapur/hardware_interfaces](https://github.com/sksalapur/hardware_interfaces) | `voltage-17` |
| `hardware/voltage/interfaces` | [sksalapur/hardware_voltage_interfaces](https://github.com/sksalapur/hardware_voltage_interfaces) | `voltage-17` |
| `packages/apps/FMRadio` | [sksalapur/packages_apps_FMRadio](https://github.com/sksalapur/packages_apps_FMRadio) | `voltage-17` |
| `packages/modules/Bluetooth` | [sksalapur/packages_modules_Bluetooth](https://github.com/sksalapur/packages_modules_Bluetooth) | `voltage-17` |
| `packages/modules/Wifi` | [sksalapur/packages_modules_Wifi](https://github.com/sksalapur/packages_modules_Wifi) | `voltage-17` |

---

## Credits

This port stands directly on the shoulders of the camellia, dm700-devs, LineageOS, and VoltageOS communities:

- **[cristidclxvi](https://github.com/cristidclxvi)** — LineageOS 23.2 & 24.0 (`android_device_xiaomi_camellia`, 4.14.357-openela kernel + Linux 5.10 BPF backport, MT6833 connectivity kernel modules, MediaTek IMS fork, extensive hardware documentation & platform patches).
- **[dm700-devs](https://github.com/dm700-devs/device_xiaomi_camellia)** contributors — `rio004`, `bengris32`, `Zinadin Zidan`, `SahilSonar`, `Matsvei Niaverau`, `Jerry Zhang`, `Arne Coucheron`, and `Arian` (power HAL extension, vendor sepolicy, init scripts, extract-utils base).
- **[fieldmar](https://github.com/fieldmar)** — VoLTE IMS root-cause fix, `gold` Wi-Fi/BT firmware, Codec2 MediaTek fence-leak patch, MP3 decoder crash fix (`c2.mtk.mp3.decoder` removal), and Wi-Fi repeater hotspot.
- **[Clément Songis](https://github.com/clement-songis)** — LineageOS charging control & fast-charge toggle, zram writeback & lmkd tuning, A2DP reconnect fix, and `camellian` NFC testing.
- **[Sushrut1101](https://github.com/Sushrut1101)** — Selected/shipped `gold` connsys firmware set on `dm700-devs`.
- **[PawelKowalsky](https://github.com/PawelKowalsky)** — Tested and reviewed `fieldmar`'s PRs (incl. MP3 decoder fix) on POCO M3 Pro 5G.
- **[Aryan Sinha (techyminati)](https://github.com/techyminati)** — Unified `android_vendor_mediatek_ims` package for Android 16+.
- **[VoltageOS](https://github.com/VoltageOS)** & **[LineageOS](https://github.com/LineageOS)** — Base ROM, frameworks, and MediaTek common HALs.
- **[SantiPT007](https://github.com/SantiPT007)** & **[_aLpHa](https://github.com/aLpHa-Git-69/kernel_xiaomi_mt6833_66)** — Linux 6.6 (`android15-6.6`) MT6833 kernel port (`camellia-6.6-r2.0`) powering `FLUX`.
- **[tiann & KernelSU contributors](https://github.com/tiann/KernelSU)** — Official upstream KernelSU (`v3.3.2`) for the optional `FLUX-KSU` variant.
- **Google Antigravity** — Development assistance with debugging, scripting, and documentation.

## License

Apache-2.0, see [LICENSE](LICENSE). Two files under `prebuilt/` are not covered by it:

- `prebuilt/dtbo.img` is Xiaomi's factory device tree overlay, shipped byte-for-byte because published kernel sources do not include its `.dts` overlay.
- `prebuilt/dtb/camellia.dtb` is GPL-2.0-only, compiled from the kernel repository.

Proprietary configuration files under `configs/` and `prebuilt/apps/MiRemote/MiRemote.apk` remain the property of Xiaomi / MediaTek and are redistributed unmodified from stock MIUI.
