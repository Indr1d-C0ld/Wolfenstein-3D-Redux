"""Verify the room metadata and guard animation aliases against the source archives."""
from pathlib import Path
import sys,zipfile,io,json,wave
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from ombre037 import masks
from PIL import Image
pk=root/'mod/pk3'
n=0
for mask in masks(range(1000)):
    assert len(mask)==4096 and 0 in mask and max(mask)>1
    assert not any(mask[:64]+mask[-64:]+mask[::64]+mask[63::64])
    n+=1
assert n==1000
print('ROOMS037_OK',n)
with zipfile.ZipFile(pk/'hush037-42-peace-it.pk3') as z,zipfile.ZipFile(pk/'cut036-42-peace-it.pk3') as old,zipfile.ZipFile(pk/'ambiente023.pk3') as sprites:
    for m in json.loads(z.read('spedizione.json')):
        key='maps/'+m['map']+'.wad'
        assert z.read(key)==old.read(key)
        assert z.read('room037%d.bin'%m['floor'])==m['map'].encode()+next(masks([m['seed']]))
    for page in [200,208,216,224,232]:
        for j in range(1 if page==200 else 6):
            data=z.read(f'textures/R{page+500}00{j:02d}.png')
            assert data==sprites.read(f'textures/R{page}00{j:02d}.png')
            assert Image.open(io.BytesIO(data)).size==(256,256)
    for i in range(3):
        with wave.open(io.BytesIO(z.read(f'sounds/HUSH37{i}.wav'))) as w:
            assert w.getframerate()==22050 and w.getnchannels()==1 and w.getnframes()==11025
print('PACK037_OK 3 unchanged maps, 25 preserved guard frames, 3 PCM')
