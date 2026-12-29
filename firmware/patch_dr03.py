"""Generate DR03 application and recovery files offline from a supported full dump."""
import argparse
import hashlib
from pathlib import Path
import lix_direct_patch_v2 as v2
import lix_v3_build as v3

SETTINGS = slice(0x8400, 0x8600)
APP_SIZE = 0xF000
HASHES = {
    'stock': '132af6ca680291313eafcd96b7d2c79d90cb8a8fa7e7fa86cf5ccd56526a78bb',
    'v2': '23665aa1990c95cd5c7ac73533fffe163f4c29e604ae03e639f7748cb548ec29',
    'v3': '3b4f00e25f630d1d17000434184cea212b70ffd86295f9294dcd248c8d4feda3',
}
def sha(data):
    return hashlib.sha256(data).hexdigest()

def normalized(data):
    copy = bytearray(data)
    copy[SETTINGS] = bytes(0x200)
    return sha(copy)

def patch(data):
    if len(data) != 0x10000:
        raise ValueError('Expected exactly 65536 bytes of full flash')
    kind = next((k for k, h in HASHES.items() if h == normalized(data)), None)
    if kind not in ('stock', 'v2'):
        raise ValueError('Already DR03 or unsupported firmware; no output written')
    out = bytearray(data)
    payload = v3.payload()
    out[v2.HOOK:v2.HOOK+3] = bytes.fromhex('02 70 00')
    out[v2.BASE:v2.BASE+len(payload)] = payload
    out[0x6cd5:0x6cd9] = b'DR03'
    if (normalized(out) != HASHES['v3'] or out[SETTINGS] != data[SETTINGS]
            or out[APP_SIZE:] != data[APP_SIZE:]):
        raise ValueError('Output validation failed')
    return bytes(out), kind

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('full_dump', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    data = args.full_dump.read_bytes()
    try:
        out, kind = patch(data)
    except ValueError as exc:
        parser.error(str(exc))
    args.output.mkdir(parents=True, exist_ok=False)
    for name, blob in [('dr03_app.bin', out[:APP_SIZE]), ('rollback_app.bin', data[:APP_SIZE]),
                       ('full_backup.bin', data)]:
        (args.output/name).write_bytes(blob)
        print(name, len(blob), sha(blob))
    print('Input:', kind, '| No device accessed. Keep backup private.')
    if kind == 'stock':
        print('Direct stock-to-DR03 route is offline-verified only, not hardware-tested.')

if __name__ == '__main__':
    main()
