"""Build Orbit, an oblique 8x16 PSF1 from the two Astra bitmap alphabets."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
base = (root/'kernel.inc').read_text()
nova = (root/'studio.inc').read_text().split('nova11:\n')[1]
table = [bytes(8) for _ in range(256)]
rows = re.findall(r'^ glyph ([0-9,]+)$', base, re.M)
assert len(rows) == 95
for i, line in enumerate(rows, 32):
    table[i] = bytes([4*int(v) for v in line.split(',')]+[0])
letters = b'0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz'
lines = re.findall(r'^ db (0x.*)$', nova, re.M)
assert len(lines) == len(letters)
for c, line in zip(letters, lines):
    table[c] = bytes(int(v,16) for v in line.split(','))
psf = bytearray([0x36,0x04,0,16])
for glyph in table:
    for y in range(16):
        row = glyph[y//2]
        if y < 5 and not row & 128:
            row <<= 1
        if y >= 11 and not row & 1:
            row >>= 1
        psf.append(row)
assert len(psf) == 4100
(root/'docs/orbit.psf').write_bytes(psf)
