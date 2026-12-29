# Verification — release preparation

## Hardware evidence from the original project
- Preview 7 was compiled and run on the original Windows machine. Tester reported native color pickers work in other hardware modes, Steady has no per-LED controls (expected), selecting Direct enables it and disabling Direct restores the previous mode.
- Screenshot showed 30.0 complete frames/s, 180 USB reports/s, 0 current overruns, session 8,297 frames, 0 session errors and 0 session overruns. That reflects one reported run, not exhaustive QA.
- Earlier DR03 testing passed eight LED mapping, three zones, Effects spatial effects, switching hardware modes, and keyboard functionality. The project owner selected V3 as default, not V4.
- The plugin source/project/metadata and portable test sources were checked byte-for-byte against the uploaded working build folder. Its compiled DLL reports Preview 7 and DR03 in its strings. No reproducible Windows build comparison was performed.

## Rerun during packaging
- Preview 7: 10 portable C++ test programs, all passed against the actual supplied OpenRGB SDK with GCC/C++17/warnings-as-errors.
- Preview 8: 14 portable C++ test programs, all passed against the same SDK; polling analyzer test passed.
- DR03: exact reproduction of the matched V3 application from the V2 backup. Normalized stock-to-V3 result matched; settings retention and unsupported input rejection checks passed. 10,240 instruction-level emulator cases and 5,000 frame planner cases passed. This is a limited emulator, not full MCU simulation.
- Diagnostics: 20,000 planner cases passed.
- V4: offline two-byte candidate generated, byte-identical to earlier candidate. No physical testing.

## Not verified
Fresh Windows Qt/MSVC plugin rebuild, other OpenRGB host versions, new hardware tests, Linux/macOS, first-time stock-to-DR03 flashing, V4 hardware behavior, Preview 8 Windows build/UI/HID, or fresh Rust compilation of the packaged Sinowisp source (original locally built variant previously read/wrote and verified the mouse). The portable tests do not establish firmware flash safety, guarantees of polling rate, or game latency. Public GitHub release has not yet been created.
