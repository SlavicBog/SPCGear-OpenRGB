# SPC Gear OpenRGB

An unofficial OpenRGB plugin for the **SPC Gear GK650K keyboard** and **LIX+ mouse**. What started as a way to synchronize my old peripherals grew into USB protocol research, LED mapping and an optional mouse firmware extension that enables live, individually addressable RGB.

**[Download the recommended release — v0.12 Preview 7](https://github.com/SlavicBog/SPCGear-OpenRGB/releases/tag/v0.12-preview7)** · [Build from source](BUILD.md) · [Firmware guide](firmware/README.md)

## Supported devices

| Device | Available features |
| --- | --- |
| **GK650K keyboard** (3299:4E93, ANSI) | Per-key RGB, live OpenRGB effects, adjustable refresh rate and effect orientation. No firmware modification required. |
| **LIX+ mouse** (3299:4E52, SPG050 / V818) | Built-in lighting modes, brightness, speed and color palettes using the original firmware. |
| **LIX+ with DR03 firmware** | Everything above for the mouse, plus live control of eight individual LEDs across three zones. |

Tested on the listed hardware revisions with Windows x64, OpenRGB plugin API 5 and Qt 6.8.3 (MSVC 2022).

## Installation

1. Open the [Preview 7 release](https://github.com/SlavicBog/SPCGear-OpenRGB/releases/tag/v0.12-preview7) and obtain the Windows x64 plugin DLL. If no DLL is attached, check [Actions](https://github.com/SlavicBog/SPCGear-OpenRGB/actions) for a successful Windows build artifact or [build it yourself](BUILD.md).
2. Close OpenRGB completely. Back up any existing version of the plugin outside the plugins folder.
3. Place `OpenRGBSPCGearPlugin.dll` in your OpenRGB plugins folder (usually `%APPDATA%\OpenRGB\plugins`).
4. Restart OpenRGB and enable the SPC Gear plugin if necessary.

Use only one RGB controller at a time; close the original SPC Gear software while using OpenRGB. Installing or updating the plugin **does not flash your mouse**.

## Using the plugin

### GK650K keyboard

Before starting OpenRGB, set the keyboard to **Static** in the original SPC Gear software, then close that software.

- Select **Direct** in OpenRGB to control individual keys or use the OpenRGB Effects plugin.
- Use the **SPC Gear** tab to rotate or flip the effect layout.
- Choose a refresh rate between 10 and 60 FPS (30 FPS by default). Higher rates are experimental; actual USB refresh is displayed in the plugin.

### LIX+ with original firmware

Select a built-in lighting mode in the **Devices** tab. Choose a palette slot, edit its color and use **Save To Device** to apply the settings. Additional palette controls are available in the SPC Gear tab.

The original firmware's Steady mode uses one color for the mouse. If all you want is hardware lighting, **you do not need to modify the firmware**.

### LIX+ with the DR03 firmware extension

**What is DR03?** DR03 is the name of the V3 custom firmware extension developed for this project. The original LIX+ firmware supports its own effects but does not expose the live, per-LED control needed by OpenRGB's spatial effects. DR03 adds commands that update RGB colors directly in RAM, without continually saving lighting profiles.

It retains the original firmware's normal functions and enables:

- Eight individually controllable LEDs: scroll wheel, logo and six strip LEDs.
- Three lighting zones and support for OpenRGB Effects.
- Live RGB streaming capped at 30 complete FPS, with adaptive USB pacing and unchanged-frame skipping.
- Automatic preparation for Direct mode and restoration of the previous hardware lighting mode when leaving Direct.

Once DR03 is installed, select **Direct** in Devices or enable it in the SPC Gear tab. You can also use Direct for a static, individually colored LED layout. If you already have DR03 installed, no firmware update is needed.

> [!WARNING]
> DR03 is optional. Flashing firmware can permanently disable the mouse. A matching USB ID alone is not enough to establish compatibility. The tested upgrade was V2 to V3; direct stock-to-DR03 generation has been verified offline but has not been physically tested.

**Read the [firmware guide](firmware/README.md) before attempting a patch.** It explains how to identify the firmware, build the flasher, obtain and verify your own private backup, generate the patched application and prepare a rollback. No original or patched manufacturer firmware binaries are distributed.

## Project status

Preview 7 is the recommended release. Both devices were physically tested, including mouse LED mapping, spatial effects and hardware mode transitions. Automated builds and portable tests are also provided.

A few limitations remain:

- No automatic hotplug recovery, verified Linux/macOS builds or verified support for other hardware revisions.
- The keyboard's native hardware effects and onboard custom profiles are not exposed by this plugin; the side lighting is not independently controlled.
- Mouse hardware settings may persist; Direct colors are volatile. Palette UI depends on the OpenRGB version, and optional mixed-color optimization can briefly display the base color.
- No improvement in mouse polling rate, DPI reliability or gaming input latency is claimed.

Preview 8 (further host-side optimizations) and V4 (mouse polling research) are included for developers under `experimental/`. Neither is recommended for normal use; V4 is not required for DR03.

## Documentation

| Guide | Contents |
| --- | --- |
| [Build and installation](BUILD.md) | OpenRGB SDK, Qt/MSVC, compilation and plugin installation |
| [LIX+ firmware](firmware/README.md) | Identification, backup, patch preparation and recovery precautions |
| [Protocol notes](PROTOCOL.md) | USB commands, lighting behavior and LED mapping |
| [Verification](VERIFICATION.md) | Hardware test evidence, automated tests and untested paths |
| [Changelog](CHANGELOG.md) | Development history |
| [Third-party notices](THIRD_PARTY.md) | Source attribution and licensing |

## A personal note

I've always had a soft spot for SPC Gear. Unfortunately, my GK650K had suffered some water damage before this project, and over time certain keys stopped registering reliably. This was a pre-existing hardware issue, not something caused by the plugin.

Over Christmas 2026, I decided it was finally time to replace my old peripherals. My new keyboard, the **MCHOSE JET75**, will be the subject of my next project.

In a way, this project is my goodbye to the SPC Gear setup I've enjoyed for years. Rather than just retiring the devices, I wanted to leave something useful behind for anyone still using them. I hope the plugin and the research here help keep these peripherals useful for a little longer.

I'm wrapping up active development, but the source and research are here for anyone who wants to continue where I left off. Contributions, bug reports and findings from other hardware revisions are welcome.

— **SlavicBog**

## Acknowledgements & license

- **Le Philousophe / OpenRGB** — the EVision V2 protocol implementation and Endorfy 104-key LED slot map that formed the basis of the GK650K driver. The mapping was also validated on the physical GK650K.
- **Adam Honse (CalcProgrammer1), herosilas12 (CoffeeIsLife), and OpenRGB contributors** — EVision driver work, plugin API and OpenRGB itself.
- **cocoTea ([cocoKoniQ/signalrgb-spc-gear](https://github.com/cocoKoniQ/signalrgb-spc-gear))** — related GK630K SignalRGB protocol reference and earlier SPC Gear RGB work.
- **Karolis Stasaitis / [Sinowisp](https://github.com/carlossless/sinowisp)** — the ISP utility on which the modified LIX+ flasher is based.

Special thanks to everyone keeping older hardware supported through open-source software.

The project plugin (including adapted EVision V2 code), firmware patch code and tools are licensed under [GPL-2.0-only](LICENSE). Sinowisp retains its separate MIT license. Original authors retain their respective copyrights; see [third-party notices](THIRD_PARTY.md) for precise provenance.

This is an independent community project, not affiliated with SPC Gear, Endorfy, OpenRGB or Sinowealth.
