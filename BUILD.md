# Build and install (Windows x64)

The known working build used Qt 6.8.3 MSVC 2022 x64 and OpenRGB plugin API 5. The OpenRGB source archive in the development machine identified commit `a4244aba79073d6f41990194dec41807824fab24`; the plugin interface, controller header and HID import library matched that archive byte-for-byte. Plugin ABI compatibility is not guaranteed by the version number alone.

Prerequisites:
- Visual Studio 2022 Build Tools with Desktop development with C++ and Windows SDK.
- Qt 6.8.3 MSVC 2022 64-bit including qmake.
- [OpenRGB source at the matching commit](https://gitlab.com/CalcProgrammer1/OpenRGB/-/archive/a4244aba79073d6f41990194dec41807824fab24/OpenRGB-a4244aba79073d6f41990194dec41807824fab24.zip). Extract and rename the root folder to `OpenRGB-master` inside `plugin/`. It must contain `OpenRGBPluginInterface.h`, `RGBController/` and `dependencies/hidapi-hotplug-win/`.
- An installed Windows OpenRGB build compatible with those headers and the Qt/MSVC ABI, plus its existing HID library.

From **x64 Native Tools Command Prompt for VS 2022**, in the repository:

```bat
cd plugin
test.cmd
build.cmd
```

If Qt lives elsewhere, edit the Qt path in build.cmd. If using a different SDK, use a fresh directory and verify ABI against your host. The resulting `release\OpenRGBSPCGearPlugin.dll` is the only plugin file to install; do not copy any dependencies over OpenRGB's own DLLs. Close OpenRGB fully, back up any current plugin DLL **outside** its plugins directory and copy the new DLL into the configured plugins directory (commonly `%APPDATA%\OpenRGB\plugins`). Restart and confirm version 0.12-preview7. Restore the old DLL with OpenRGB closed if it fails. No firmware flash required for plugin updates.

Portable tests on Linux (not the whole Windows plugin):

```sh
bash plugin/test.sh /absolute/path/to/OpenRGB-master
```

Preview 8 contains its own complete source and test commands; provide the same SDK in that folder if building experimentally. Do not copy its files over Preview 7 until tested.
