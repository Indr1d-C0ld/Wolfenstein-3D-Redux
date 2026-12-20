"""Attach room footprints to the exact 036 maps, with no changes to geometry."""
from varchi036 import generate,pack,zipfile,sys,json
from pathlib import Path
import subprocess
from materiali036 import wave,io,np,gaussian_filter
root=Path(__file__).resolve().parents[1]
def masks(seeds):
    js="""import {generate} from './005-generatore/genera.mjs'
    console.log(JSON.stringify(JSON.parse(process.argv[1]).map(s=>generate(s).rooms)))"""
    rooms=json.loads(subprocess.check_output(['node','--input-type=module','-e',js,json.dumps(list(seeds))],cwd=root))
    for group in rooms:
        mask=bytearray(4096)
        for i,r in enumerate(group,1):
            for y in range(r['y'],r['y']+r['h']):
                for x in range(r['x'],r['x']+r['w']):
                    assert not mask[y*64+x]
                    mask[y*64+x]=i
        yield bytes(mask)
def sound(k):
    sr=22050;t=np.arange(sr//2)/sr
    rng=np.random.default_rng(370+k)
    n=rng.normal(size=len(t))
    a=np.zeros_like(t)
    for i,delay in enumerate(([0,.062] if k<2 else [0,.084,.152,.2])):
        dt=np.maximum(0,t-delay)
        if k<2:
            v=gaussian_filter(n,4 if not i else 1)*.52+np.sin(2*np.pi*(116-70*dt)*dt)*.24
        else:
            v=n*.08+sum(np.sin(2*np.pi*f*dt)*.17 for f in (943,1782,2950,4794))
        a+=v*(dt>0)*np.exp(-dt*(37 if k<2 else 28))*(.5**i)
    out=io.BytesIO()
    with wave.open(out,'wb') as w:
        w.setparams((1,2,sr,0,'NONE','NONE'))
        w.writeframes((a/abs(a).max()*[2400,8300,26500][k]).astype('<i2').tobytes())
    return out.getvalue()
def create(seed,peace,lang):
    src,tags=generate(seed,peace,lang)
    with zipfile.ZipFile(src) as z:files={k:z.read(k) for k in z.namelist()}
    manifest=json.loads(files['spedizione.json'])
    for j,mask in enumerate(masks([m['seed'] for m in manifest])):
        files[f'room037{j+1}.bin']=tags[j].encode()+mask
    # A guard facing yaw zero used the same page IDs as several later props.
    with zipfile.ZipFile(root/'mod/pk3/ambiente023.pk3') as z:
        for page in (200,208,216,224,232):
            for j in range(1 if page==200 else 6):
                files[f'textures/R{page+500}00{j:02d}.png']=z.read(f'textures/R{page}00{j:02d}.png')
    info=''
    for i,n in enumerate(['soft','step','coin']):
        info+=f'hush/{n} HUSH37{i}\n'
        files[f'sounds/HUSH37{i}.wav']=sound(i)
    files['sndinfo.txt']=files.get('sndinfo.txt',b'')+b'\n'+info.encode()
    out=src.with_name(src.name.replace('cut036','hush037'))
    pack(out,files)
    return out,tags
if __name__=='__main__':
    out,tags=create(int(sys.argv[1]),sys.argv[2]=='visita',sys.argv[3])
    print(tags[0],out)
