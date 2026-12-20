"""Generate offline strips for the 013 turntable, directly from the game bank."""
import sys,zipfile,io
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from remaster013 import bank,codes,extra,angles,poses,work
directory=work/'tavola'
directory.mkdir(parents=True,exist_ok=True)
with zipfile.ZipFile(bank) as z:
    for k in range(3):
        for f in range(34):
            key=codes[k]+poses[f] if f<26 else extra[k]+poses[f-26]
            strip=Image.new('RGBA',(4096,256))
            for i,a in enumerate(angles):
                im=Image.open(io.BytesIO(z.read(f'sprites/{key}{a}.png')))
                strip.paste(im,(i*256,0))
            strip.save(directory/f'{k}-{f}.png',compress_level=2)
