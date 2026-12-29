# SPC Gear OpenRGB v0.12 Preview 7

**Source-only Windows plugin. Keep the existing LIX+ V3 / DR03 firmware. Do not flash anything for this update.**

Based directly on SPCGear-v0.12-preview6.zip (SHA-256:
`f9f51f147964fea4425f7b667a58985b0fa35dc582cac18e1d98dc29e3d6b521`).
The OpenRGB source used for API inspection and native palette compilation was
OpenRGB-master(1).zip (SHA-256:
`e9001db12bc27d68bcb0beba2995804cd1c36ec060f6eb6120b158ff591c8a23`).

## Build and installation

1. Close OpenRGB completely, including its tray process. Close the original SPC LIX+ software.
2. Keep your working Preview 6 DLL somewhere outside the OpenRGB plugins folder.
3. Extract this ZIP over your existing plugin source folder (or use a fresh folder).
   Preserve the matching `OpenRGB-master` source subfolder with the plugin API v5 headers and hidapi-hotplug library.
4. Open **x64 Native Tools Command Prompt for VS 2022**.
5. Run:

   ```bat
   cd /d "%USERPROFILE%\Desktop\openrgbreverseengeneering"
   if exist Makefile nmake clean
   build.cmd
   ```

   The supplied build.cmd uses Qt 6.8.3 MSVC 2022 x64 at
   C:\Qt\6.8.3\msvc2022_64. Adjust that path only if necessary.
   If a clean from older qmake output fails, build in a fresh source folder instead.
6. Only after a successful build, install the new DLL:

   ```bat
   copy /Y "release\OpenRGBSPCGearPlugin.dll" "%APPDATA%\OpenRGB\plugins\OpenRGBSPCGearPlugin.dll"
   ```

   If your OpenRGB instance uses a different plugins path, use that existing path.
   Restart OpenRGB and confirm the plugin version shows **0.12-preview7**.
   Rollback: quit OpenRGB and restore the old Preview 6 DLL. No firmware rollback needed.

## New behavior

- Select a hardware mode in Devices; one commit is scheduled after 450 ms of mode selection settling.
  Switching modes quickly coalesces pending selections; repeated UpdateMode events within the current
  mode do not rearm the timer. The selected mode's parameters at timer expiry are used.
- For palette, speed or brightness edits in the selected mode, use native **Save To Device**.
  If OpenRGB automatic color updates are disabled, first click Apply Colors. Native color slots:
  Steady 1; Breathing 5–7; Colorful Steady 8; Flicker 2. Choose a slot in the native Color/LED
  dropdown before changing its color. Backup tab action **Edit selected hardware mode palette**
  now lets you choose any specific color and edit it independently. The tab's Apply remains available.
- Direct is available only for DR03. Select Direct or enable the plugin checkbox. Selecting a
  hardware mode stops streaming immediately when the mode callback is processed; the chosen mode
  is then committed. Unchecking Direct while still in Direct returns to the hardware mode active
  on entry. The three zones and eight record indices are unchanged.
- Direct uses the same persistent six-byte D0/D1 transport, existing latest-frame queue and
  conservative differential planner; the optional mixed-color fill remains opt-in.
- 30 FPS remains a ceiling, not a goal pursued at the expense of input responsiveness.
  The worker observes each successful HID transfer. The frame scheduler reserves 5–12 ms
  of inter-frame USB idle time using a decaying high-water transfer estimate; spikes
  may lower the frame rate temporarily. Full frames are never deliberately truncated to
  meet the budget, and no catch-up bursts are scheduled. This is a host pacing policy,
  not USB bandwidth reservation by the operating system.
- At a measured normal 3 ms/report, eight reports take about 24 ms and a 6 ms reserve fits
  comfortably inside 33.333 ms. This is a calculation, not a new mouse benchmark.
- Profile writes use a fresh 131-byte read, modify only recognized lighting fields, skip
  unchanged profiles and read back for verification. Byte 3 is exempt because of its
  transport-length role. Every other byte must match. A verification failure reports
  an error and retains the lighting backup rather than retrying. Restore only copies
  known lighting fields; current DPI/polling/button data remains in the outgoing profile.
- Profile writes may persist to flash. Direct effects never call the profile writer.
  Mode switching and explicit Save can persist changes; do not use hardware mode selection
  as a high-frequency animation mechanism. Do not use the vendor software concurrently.
- GK650K mapping, orientation logic, USB query, packet generation, refresh rate choices and
  worker are unchanged from Preview 6.

## Local verification and limitations

Run `test.cmd` from the VS 2022 prompt, with the source SDK in the same folder.
Alternatively run `./test.sh /path/to/OpenRGB-master` using GCC on Linux.
Test programs exercise production headers, including the actual supplied OpenRGB
RGBControllerInterface.h. All 10 test executables passed in the development environment
with GCC, C++17 and warnings-as-errors. See TEST-RESULTS.txt.

The complete Qt/MSVC Windows plugin could not be built here (Windows SDK and Qt development
toolchain are not installed). Actual USB transactions, the native OpenRGB UI, Effects
plugin integration, the keyboard and gaming/input latency were **not** retested on hardware.
Full-profile readback is deliberately strict; if this device normalizes other fields, the
operation may report a verification failure even if lighting appears to change.

The supplied OpenRGB checkout has multi-color dropdown handling and preserves the color
selection on mode-update refresh. An older installed OpenRGB build might still reset the
selection; use the fallback palette editor in that case. No OpenRGB host patch is included.
Profile transitions still use synchronous HID on the GUI thread; an unusually slow or
blocked Windows HID call can delay a transition. A multi-packet DR03 frame is not an
atomic hardware transaction and stopping or failing mid-frame can leave a transient mix.
No hotplug changes or new firmware are included.

## Suggested one-pass hardware test

- Native palette: Colorful Steady (8 colors), Breathing (5 then 7), Flicker (2);
  choose individual entries, Apply Colors if needed, then Save To Device.
- Mode transitions: Steady -> Direct -> Wave -> Direct -> checkbox off;
  check that Wave returns and Effects lists the mouse again without restarting.
  Test fast hardware-mode browsing and Save of unchanged settings.
- Effects: solid fill, Mosaic and Rainbow Wave. Check the per-second and
  session stats, particularly full frames, peak, p99, overruns and idle reserve.
- Input: verify current 1000 Hz polling rate and DPI after the mode tests and a replug;
  test keyboard lighting and orientation, and a short game session if desired.
- If the plugin reports an error, stop effects, save the status text and report it.
  Do not reflash. Reinstall Preview 6 if needed.
