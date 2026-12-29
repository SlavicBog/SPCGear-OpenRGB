# Third-party notices and provenance

- OpenRGB: [upstream](https://gitlab.com/CalcProgrammer1/OpenRGB), GPL-2.0, used through its plugin API. Build against commit a4244aba79073d6f41990194dec41807824fab24. No host tree, SDK binaries or OpenRGB application distribution included.
- Qt 6.8.3 and HIDAPI/hidapi-hotplug: build/runtime dependencies from their respective providers and the matching OpenRGB installation. No Qt or HID redistribution in this repository.
- Sinowisp 2.1.0: [upstream](https://github.com/carlossless/sinowisp), copyright 2023 Karolis Stasaitis, MIT. The local variant modifies device/ISP selection, flashing behavior, CLI and adds a Windows build helper. Original license retained under vendor/sinowisp-lix/LICENSE. Registry Cargo.toml adjusted to omit upstream hardware-test targets whose binary fixtures are not included. Dependencies remain upstream crates referenced by Cargo.lock.
- Firmware patch sources were developed for the documented device and use compact machine-code hooks; manufacturer application, configuration and bootloader images are deliberately not distributed. Device software installers, packet captures and full firmware dumps are not part of this source distribution.

## Keyboard implementation provenance

### OpenRGB EVision V2

The early GK650K Python test and mapper scripts explicitly identified the supplied OpenRGB EVisionV2KeyboardController as their protocol basis. The current plugin's packet structure, checksum and direct RGB commands follow that implementation; the full 104-entry hardwareSlots array matches the upstream endorfy_map entry for entry. The project's GK650K physical mapping tests confirmed slot assignments. The plugin adapts the method and map for the GK650K rather than claiming discovery of the original EVision V2 protocol.

- **Le Philousophe**, original EVision V2 keyboard driver and RGB controller, dated 25 December 2022. Original SPDX: GPL-2.0-only. Reference revision: [OpenRGB 6eac59cea47a2f5cfb5da0d00d6cb7793905807b](https://gitlab.com/CalcProgrammer1/OpenRGB/-/tree/6eac59cea47a2f5cfb5da0d00d6cb7793905807b/Controllers/EVisionKeyboardController). Relevant files: EVisionV2KeyboardController.cpp/.h and RGBController_EVisionV2Keyboard.cpp/.h. The adapted source remains GPL-2.0-only, with modification notices in both plugin versions.
- **Adam Honse (CalcProgrammer1)**, earlier OpenRGB EVision keyboard driver and RGB controller (March 2020); **herosilas12 (CoffeeIsLife)** and **Adam Honse**, OpenRGB plugin API (per OpenRGBPluginInterface.h). Thanks to the OpenRGB contributors. The older research revision above is distinct from the SDK revision pinned for the current plugin build.
- **Project contributions:** GK650K-specific device identification, actual ANSI key mapping/validation, virtual-controller integration, orientation controls, packet response handling, refresh scheduling and frame suppression, and the separate LIX+ protocol investigation and direct RGB firmware extension.

### Related SignalRGB GK630K reference

[cocoKoniQ/signalrgb-spc-gear](https://github.com/cocoKoniQ/signalrgb-spc-gear), supplied research archive revision b105e17b9a62c251f65a7c1f6d1966c72d6f7a0b, credits **cocoTea** in its MIT license and package metadata. We acknowledge its related SPC Gear GK630K RGB and EVision protocol work. The research archive contains its JavaScript implementation, with similar protocol fields, but the available project records do not establish direct source-code reuse from it. Our implementation uses 54-byte chunks and validates HID replies, whereas that reference uses 48-byte chunks; our GK650K driver is not the SignalRGB plugin itself.

For completeness the supplied reference's original MIT notice is retained below verbatim:

MIT License

Copyright (c) 2026 cocoTea

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
