# SPC Gear OpenRGB

Unofficial Windows OpenRGB plugin and optional LIX+ firmware extension, developed through USB protocol investigation and hardware testing. Not affiliated with SPC Gear, Endorfy, OpenRGB or Sinowealth.

**Recommended release: v0.12-preview7 (pre-release).** Keep DR03/V3 if already installed. No firmware modification is needed for the keyboard or stock mouse lighting modes.

| Device | USB ID | Support |
|---|---|---|
| SPC Gear GK650K (tested ANSI layout) | 3299:4E93 | Per-key RGB, Direct effects, orientation and refresh controls |
| SPC Gear LIX+ (SPG050, tested V818 firmware) | 3299:4E52 | Hardware lighting modes and palettes on supported firmware |
| Same LIX+ with DR03/V3 | 3299:4E52 | Direct RGB for eight individually addressable records in three zones |

Other hardware revisions and layouts have not been verified. This is not a general-purpose firmware updater.

## Get started

1. See [build and installation](BUILD.md) for the matching OpenRGB SDK, Qt and MSVC.
2. Close SPC vendor software and use only one lighting controller at a time.
3. For the GK650K, set Static in its vendor software first.
4. Mouse stock hardware modes: select the mode in Devices, select its palette slot, edit the color and use **Save To Device**. Hardware Steady is single-color by design; for static individual LEDs, use Direct on DR03.
5. On DR03, select Direct in Devices or enable it in the SPC Gear tab. The Effects plugin can use the mouse without restarting. Disable Direct to restore the previous hardware mode. Direct is limited to 30 complete FPS and skips unchanged frames; adaptive pacing reserves idle time between frames. Mixed-color fill optimization is optional and can briefly display the base color.

For the owner of the verified hardware revision who intentionally wants to modify firmware, read [firmware documentation](firmware/README.md) first. **Flashing can permanently disable the mouse.** There is no automatic flash operation in the plugin.

## Project structure

- `plugin/`: recommended Preview 7 source and tests.
- `firmware/`: offline DR03 generator and private-dump tests; no manufacturer firmware images.
- `tools/`: version identification, mapping, RGB diagnostics and input timing/configuration tools.
- `vendor/sinowisp-lix/`: modified MIT-licensed Sinowisp 2.1.0 flasher source; optional.
- `experimental/preview8/`: subsequent host optimization source; not Windows-built or device-tested.
- `experimental/v4/`: untested polling override research; not recommended.
- [Verification](VERIFICATION.md), [changelog](CHANGELOG.md), [protocol notes](PROTOCOL.md), [third-party notices](THIRD_PARTY.md).

## Known limitations

No Linux/macOS plugin build, automatic hotplug recovery, other revisions, or universal firmware support is claimed. Native palette dropdown behavior depends on the OpenRGB host version. Profile writes can persist; never stream hardware mode changes. Direct is volatile and may leave the last color until mode change or reconnect. Input timing measurements are host event arrivals, not electrical or end-to-end latency. The original LIX+ firmware sometimes showed inconsistent settings behavior; this project does not claim to repair that. Use V3, not V4, for normal use.

## License

Project-owned plugin, firmware patch code and tools: GPL-2.0-only (see [LICENSE](LICENSE)). Sinowisp is MIT licensed separately. OpenRGB, manufacturer firmware and vendor utilities are not bundled. See [third-party notices](THIRD_PARTY.md).
