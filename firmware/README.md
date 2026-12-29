# LIX+ DR03 (V3) firmware — optional and risky

The tested LIX+ was model SPG050, VID:PID 3299:4E52, stock version V818. V3 adds volatile RGB commands without intentionally changing DPI, polling, USB descriptors, or button routines. The eight records are mapped in [PROTOCOL.md](../PROTOCOL.md). Stock firmware remains supported for hardware lighting.

**Do not flash another revision. Firmware updates may erase configuration or brick the device.** A USB ID alone is not sufficient identification. Stop if firmware hashes do not match, if the bootloader is not recognized or if you cannot obtain and retain a consistent full backup. A backup does not guarantee recovery. No stock or patched firmware binaries are distributed here.

## Already on DR03?

Keep it. Use the plugin. The version query can be run with OpenRGB and vendor software closed:

```bat
py -m pip install hidapi
py tools\identify.py
```

## Offline preparation

This workflow requires Windows, a second working pointing device or keyboard, Python 3.10+, and the optional patched Sinowisp source (see below). Close OpenRGB and vendor software; disconnect other Sinowealth peripherals. Use a stable connection and power supply. The borrowed `glorious-model-o` device profile selects the same tested ISP protocol with explicit LIX+ USB IDs; it is not claiming these devices are interchangeable.

Build Sinowisp using Rust 1.88 and VS 2022 C++ tools. In `vendor\sinowisp-lix`, run `build.cmd`. Copy the resulting `sinowisp-lix.exe` to a **private** work directory outside the repository. Open a Command Prompt there. Reading also temporarily switches the device into ISP mode.

```bat
sinowisp-lix.exe read -d glorious-model-o --vendor_id 0x3299 --product_id 0x4E52 -s full --format bin full_backup.bin
sinowisp-lix.exe read -d glorious-model-o --vendor_id 0x3299 --product_id 0x4E52 -s full --format bin full_verify.bin
fc /b full_backup.bin full_verify.bin
```

If reads fail, disagree, or are not exactly 65,536 bytes, stop. The generator accepts only known stock/V2 full images with exact code and bootloader hashes (masking the known 512-byte settings region). It retains that region, validates the completed output, and creates a 61,440-byte application, a matching rollback application and a full private backup. Run from the private directory with the actual extracted repo path:

```bat
py "C:\path\to\SPCGear-OpenRGB\firmware\patch_dr03.py" full_backup.bin generated
```

The V2-to-V3 result was reproduced byte-for-byte against the known hardware-tested V3 application. **Direct stock-to-V3 generation is newly verified offline only, not physically tested.** This is an experimental route for new users. Do not treat it as a tested installation path; seek a maintainer review before a first flash. The generator rejects other revisions, existing V3 and unexpected changes. Save both backups somewhere separate before considering flash.

## Application-only write (experienced users)

For the already validated V2-to-V3 path, the known write syntax is:

```bat
sinowisp-lix.exe write -d glorious-model-o --vendor_id 0x3299 --product_id 0x4E52 --retry 1 --reboot true --format bin generated\dr03_app.bin
```

Only after verified preparation, use the generated application. Never flash the full backup or bootloader using this command. Do not disconnect during erase, write or verification. Confirm the firmware reports DR03, pointer/buttons/DPI/polling work, then test Direct. If a normal, functioning ISP recovery path remains available, the corresponding `generated\rollback_app.bin` can replace the app using the same write syntax. If the device is not recognized, stop rather than repeatedly guessing or forcing commands. The backup contains private device state: never post it publicly.

V4 is independent, untested polling research. It is not needed for DR03 or this release and should not be flashed as a routine update.
