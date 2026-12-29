# SPC Gear OpenRGB v0.12 Preview 8 — reliability and host optimization

**Keep the working LIX+ V3 / DR03 firmware. No flash, bootloader operation or firmware binary included.**

Built directly from the tested Preview 7 source archive, SHA-256
`a564054477dc2e5e831872a758c45cb4da49e1327f6d60b27ca21f0d4a0e9131`.
OpenRGB plugin API v5, Windows source only. Keyboard data and transport,
hardware palette metadata, persistent configuration encoder and pacing rules are unchanged.

## Install / roll back

1. Close OpenRGB completely including the tray process. Close SPC vendor software.
2. Keep the known-working Preview 7 DLL outside the plugins directory.
3. Extract this archive into your plugin development folder, preserving the existing matching
   `OpenRGB-master` SDK/source directory. Use a fresh folder if stale build output causes trouble.
4. In x64 Native Tools Command Prompt for VS 2022:

   ```bat
   cd /d "%USERPROFILE%\Desktop\openrgbreverseengeneering"
   if exist Makefile nmake clean
   build.cmd
   ```

5. After a successful build, copy the DLL and restart OpenRGB:

   ```bat
   copy /Y "release\OpenRGBSPCGearPlugin.dll" "%APPDATA%\OpenRGB\plugins\OpenRGBSPCGearPlugin.dll"
   ```

   Use your existing OpenRGB plugin directory if different. Check the version reads
   0.12-preview8. Qt path in build.cmd is Qt 6.8.3 MSVC2022 x64.
   Rollback consists only of restoring the Preview 7 DLL with OpenRGB closed.

## Changes

- Same 30 FPS ceiling and adaptive 5–12 ms idle reserve. The latest-frame mailbox now
  explicitly tracks its enqueue timestamp and preserves that timestamp when duplicate
  updates arrive. It does not keep a frame backlog. 24-bit RGB normalization prevents
  unused high color bits from causing redundant reports.
- Faster planner fast paths avoid mixed-fill searches when disabled or when no savings
  are possible. Differential tie handling is unchanged. 500,000 deterministic
  cross-version test cases produced the same command order, count and RGB values.
  Removed the per-packet mutex acquisition; cancellation uses an atomic flag.
  No raw access to OpenRGB's mutable color buffer is used.
- Full-frame and USB report counts are sampled together, so half a frame cannot
  appear in another sampling window. Partial failed or cancelled batches report
  their successful reports but are not counted as complete frames.
- Separate queue-wait, USB transfer, and queue-to-completion p95/p99/peak statistics.
  Queue wait starts when a distinct host color snapshot is accepted (not when
  an Effects plugin created it). USB frame duration includes host planning and
  report submission; it is not LED photon latency. The per-second sample buffer
  holds up to 64 samples if the UI timer is delayed; the session histogram retains
  all successful completed frames until Reset. Statistics resets during an active
  transmission are approximate sampling boundaries.
- If the Direct worker fails, streaming stops and the Retry Direct connection
  button appears. Retry checks DR03 and reads the current Steady profile, then opens
  the transport and sends a fresh full frame. It never writes persistent settings.
  No automatic retries or device reflashes. Failed initial transport start after
  successful Steady preparation now also retains the previous hardware mode so
  the user can retry or exit Direct normally.
- On unload, queued mouse mode/save callbacks are gated and invalidated by a
  session epoch; worker cancellation and join precede device teardown. No additional
  persistent lighting write is made on shutdown. The most recent RAM color may
  remain until the mouse is reconfigured or power-cycled. Disable Direct before
  closing if you want to restore the previous hardware lighting mode.
- Native Devices controls remain primary. Direct supports static per-LED colors
  and effects, while hardware Steady is intentionally single-color.
  Fallback Apply, Edit Palette and Restore controls are available under
  Show fallback lighting controls. Fast mixed fill stays opt-in, but the
  chosen setting is now remembered across restarts.

## Verification

Run `test.cmd` from the VS 2022 prompt or `./test.sh /path/to/OpenRGB-master` on GCC.
14 C++ executables passed with GCC and the supplied real OpenRGB SDK's controller header.
Python analyzer test also passed. See TEST-RESULTS.txt. The source-diff verification
confirmed that the known-working keyboard implementation is unchanged.

**Not verified here:** complete Windows Qt/MSVC plugin compilation, actual HID timing,
native UI behavior, transport recovery on physical hardware, input latency, or gaming.
The simulated transfer timing assumes 3 ms/report, not a new hardware benchmark.
Windows synchronous HID calls can still block until the OS returns; the worker checks
cancellation between packets, not within a blocking request. A physical disconnection
can leave a partial frame; a successful retry fully repaints it. Hotplug detection and
automatic reconnect are not introduced. Retry may require a plugin reload after a
physical disconnect, depending on Windows device paths.

## One-pass hardware check

- Confirm native palette, Direct selection and return to the previous hardware mode.
- With all effects stopped, set several LEDs individually in Direct. Wait a few seconds:
  unchanged mouse frames should settle at 0 FPS and 0 reports/s (keyboard independent).
- Reset session stats, then use Mosaic and Rainbow Wave with mixed fill enabled as in your
  Preview 7 test. Capture the stats including queue wait p95/p99/peak. Check 30 FPS,
  zero failures and no new persistent setting changes.
- Normal close and relaunch with Direct active, then switch to hardware modes. If a
  transport error occurs naturally, try Retry; do not intentionally interrupt a
  configuration write or attempt to induce a fault during one.
- Verify keyboard lighting and its orientation; confirm 1000 Hz / DPI after mode changes.

The optional Python analyzer generates comparable statistics from any MouseTester CSV:

```bat
python analyze_polling.py "v12p8-fill.csv" "v12p8-mosaic.csv" "v12p8-rainbowWave.csv"
```

It excludes only first/last interval (button capture boundaries), preserves every
interior gap, and reports median, P95/P99/P99.9, observed event rate and top gaps.
MouseTester event arrival timing does not directly measure the electrical polling
rate or gaming input-to-display latency. Captures should use comparable motion,
DPI, applications and duration, ideally including a fresh Effects-off control.
