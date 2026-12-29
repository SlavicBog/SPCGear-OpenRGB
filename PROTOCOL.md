# Observed LIX+ protocol

USB 3299:4E52, interface 1: vendor-defined COL03 configuration feature (Windows buffer length 520; active report read 131 bytes), COL05 six-byte command feature, COL04 input. Version query: `05 01 00 00 00 00`; config selection: `05 11 00 00 00 00`. Select before reading report ID 04. Configuration polling byte 0x0A: 01/02/03/04 represent 125/250/500/1000 Hz. Lighting mode at offset 53 (decimal). Configuration writes can persist. DR03 commands apply in hardware Steady (mode 2):

- Uniform: `05 D0 RR GG BB 01`
- Indexed: `05 D1 RR GG BB index`

Indices: 0 wheel, 1 logo, 2 leftmost strip, 3 left, 4 middle-left, 5 middle-right, 6 right, 7 rightmost. Colors are volatile; the application sends only necessary changes through a persistent feature handle. This extension does not alter report descriptors or raise mouse polling rate.

The patch hooks the known V818 application's dispatch at 0x3312 into the empty region at 0x7000, retains the original dispatch for other commands, and marks the version DR03 at 0x6CD5. The V3 candidate retains the bootloader bytes and known settings sector. No claims are made about other firmware versions.

## Diagnostics

Close OpenRGB/vendor software before exclusive RGB or configuration tests. Install Python hidapi for HID tools. From the repository:
- `py tools/identify.py`: version query.
- `py tools/lix_v3_map.py`: dry-run record mapping; `--live-v3` changes volatile RGB on DR03/Steady only.
- `py tools/lix_v3_diagnostics.py --selftest`: offline planner; `--live` explicitly enables a finite DR03 RGB benchmark.
- `py tools/lix_reliability_v2.py snapshot before.json`: read twice, save comparison snapshot (private).
- `py tools/lix_reliability_v2.py diff before.json after.json`: compare settings.
- `py tools/lix_polling.py --label baseline --seconds 30`: Windows motion event logging; keep moving the mouse and keep output private.
- `py tools/analyze_polling.py capture.csv`: analyze MouseTester CSV.

Historical DR03 diagnostics on the test device: about 333 uncapped individual feature reports/s; 41.67 distinct-color complete frames/s (eight reports/frame), 55.56 mixed (six reports/frame), and ~29.8 complete FPS at 30 FPS cap, with zero measured overruns and unchanged active configuration. Not a guarantee on other PCs.
