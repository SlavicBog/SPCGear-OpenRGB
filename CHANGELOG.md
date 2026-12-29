# Changelog

## 0.12-preview7 — recommended first public pre-release
- Native hardware palette editing / fallback editor, debounced mode transitions and restoration of the previous mode when Direct is disabled.
- DR03 gate; eight records in three zones; 30 FPS cap; adaptive idle reserve, persistent HID handle, differential frame updates and session stats.
- Protected config read/modify/write with verification; no polling or DPI modifications intended.
- GK650K mapping, orientation and worker preserved.

## Preview 8 — experimental source only
Latest-frame mailbox, duplicate normalization, planner fast paths, more detailed latency measurements and explicit recovery. Portable tests passed; not built or tested on Windows hardware.

## DR03 / V3
Indexed volatile RGB, stable tested firmware; V4 polling override remains experimental and separate.
