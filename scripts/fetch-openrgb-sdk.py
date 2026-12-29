"""Fetch the six required files from the exact OpenRGB SDK revision.

No OpenRGB SDK binaries are committed. The hashes come from the SDK used in
the original Preview 7 build. Use --archive to verify a local official archive.
"""
import argparse
import hashlib
from pathlib import Path
import tempfile
import urllib.request
import zipfile

COMMIT = "a4244aba79073d6f41990194dec41807824fab24"
URL = f"https://gitlab.com/CalcProgrammer1/OpenRGB/-/archive/{COMMIT}/OpenRGB-{COMMIT}.zip"
FILES = {
    "OpenRGBPluginInterface.h": "ec7adcdb1045e342982e4c741f25d2f4a5595a53f7f5e18a28e9d4ce890321d4",
    "filesystem.h": "e5cd96775e73e117fdfc1bf84be02a21ca292e860e7cd6f2690f8ef0c1edb5c9",
    "RGBController/RGBControllerInterface.h": "20543c30348ab9819d5f236e9635d06b21204a77ad297068878b6d63d60e1e04",
    "dependencies/json/nlohmann/json.hpp": "9bea4c8066ef4a1c206b2be5a36302f8926f7fdc6087af5d20b417d0cf103ea6",
    "dependencies/hidapi-hotplug-win/include/hidapi.h": "94022204bdcc952dbb96badaeca7d83690a1c1a39796042373c25f4ba73575ff",
    "dependencies/hidapi-hotplug-win/x64/hidapi-hotplug.lib": "28a41ce20c40b6226c9b6baca25bf62dd9d3b5fd78ee5cbd2a3874ac35d550ea",
}

def extract(archive, destination):
    verified = {}
    with zipfile.ZipFile(archive) as z:
        for relative, expected in FILES.items():
            matches = [i for i in z.infolist() if i.filename.split("/", 1)[-1] == relative]
            if len(matches) != 1 or matches[0].file_size > 16 * 1024 * 1024:
                raise ValueError(f"Missing, duplicate, or unexpectedly large SDK file: {relative}")
            data = z.read(matches[0])
            digest = hashlib.sha256(data).hexdigest()
            if digest != expected:
                raise ValueError(f"SDK hash mismatch for {relative}: {digest}")
            verified[relative] = data
    # Validate the entire input before writing anything.
    destination.mkdir(parents=True, exist_ok=False)
    for relative, data in verified.items():
        target = destination / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        print(f"Verified {relative}")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", type=Path)
    parser.add_argument("--output", type=Path, default=Path("plugin/OpenRGB-master"))
    args = parser.parse_args()
    if args.archive:
        extract(args.archive, args.output)
        return
    with tempfile.TemporaryDirectory() as temp:
        archive = Path(temp) / "sdk.zip"
        request = urllib.request.Request(URL, headers={"User-Agent": "SPCGear-OpenRGB-CI/1.0"})
        with urllib.request.urlopen(request, timeout=120) as response, archive.open("wb") as stream:
            total = 0
            while chunk := response.read(1024 * 1024):
                total += len(chunk)
                if total > 128 * 1024 * 1024:
                    raise ValueError("SDK archive exceeds 128 MiB")
                stream.write(chunk)
        extract(archive, args.output)

if __name__ == "__main__":
    main()
