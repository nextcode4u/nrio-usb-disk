"""Distribute a single integrated N-Card image to both consuming projects."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('xulumenu', type=Path)
parser.add_argument('nriotool', type=Path)
parser.add_argument('--check', action='store_true')
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
data = (root / 'nrio-usb-disk-nrio.nds').read_bytes()
if not 512 <= len(data) <= 0x40000 or len(data) % 4 or b'Integrated NRIO Driver' not in data:
    parser.error('Build the integrated N-Card target with make nrio first.')
if b'\xed\xa5\x8d\xbf Chishm\0' in data:
    parser.error('A patchable DLDI slot would interfere with the outer launcher.')
for offset, low, high in ((32, 0x02000000, 0x02280000), (48, 0x02380000, 0x023fc000)):
    start, entry, dest, size = struct.unpack_from('<4I', data, offset)
    if ((start | dest | size) & 3 or start < 512 or start + size > len(data)
            or not low <= dest <= (entry & ~1) < dest + size <= high):
        parser.error('Invalid CPU image or RAM staging overlap.')
targets = (args.xulumenu / 'arm9/binaries/nriousb.srl', args.nriotool / 'data/usb_mount.bin')
if not all(path.is_file() and not path.is_symlink() for path in targets):
    parser.error('Expected the USB payloads in both projects.')
for path in targets:
    if not args.check and path.read_bytes() != data:
        path.write_bytes(data)
    if path.read_bytes() != data:
        parser.error(f'USB image mismatch in {path}')
print(sha256(data).hexdigest(), len(data), 'bytes in both projects')
