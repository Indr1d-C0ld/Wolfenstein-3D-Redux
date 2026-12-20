"""Estrazione privata per la prova 004, solo sul campione verificato."""
from pathlib import Path
import struct
import hashlib

root = Path(__file__).resolve().parents[1]
def verified(path, digest):
    data = (root / path).read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f'Campione inatteso: {path}')
    return data

exe = verified('.re/bin/wolf.exe','744586ae10e4c488c5a1a587a99018ac984e95cc081b184c9328600409690474')
pal = exe[0x3ec1a:0x3ec1a+768]
if max(pal)>63 or hashlib.sha256(pal).hexdigest()!='9c6d75cf32e883cc936374b718b0d628e9cf449cecaa32c1415f2877aefe1670':
    raise ValueError('Palette inattesa')
v = verified('pre_assets/Wolf3D/WOLF3D/WOLF3D/VSWAP.WL6','175f3acb81cbc10297223e8916c1b90c5a0db0cf1d1d55732629624906aff083')
n, walls = struct.unpack_from('<HH',v)
pages = bytearray()
for i in range(walls):
    pos, = struct.unpack_from('<I',v,6+4*i)
    size, = struct.unpack_from('<H',v,6+4*n+2*i)
    if size != 4096 or pos+size>len(v):
        raise ValueError(i)
    pages.extend(v[pos:pos+size])
out = root/'.re/run/lab'
out.mkdir(parents=True,exist_ok=True)
for path,data in [('gamepal.dac',pal),('pareti.idx',pages)]:
    (out/path).write_bytes(data)
    print(path,len(data),hashlib.sha256(data).hexdigest())
