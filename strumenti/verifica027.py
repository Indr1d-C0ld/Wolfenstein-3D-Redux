"""Integration checks for campaign packages and archived run state."""
from pathlib import Path
import os,sys,subprocess,zipfile,json,hashlib
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/'mod'))
from spedizione027 import create
work=root/'.re/027'
for seed,lang,peace in [(42,'it',True),(42,'en',False),(4294967295,'it',False)]:
    path,tags=create(seed,peace,lang)
    digest=hashlib.sha256(path.read_bytes()).digest()
    with zipfile.ZipFile(path) as z:
        data=json.loads(z.read('spedizione.json'))
        assert len(set(tags))==3
        assert [d['seed'] for d in data]==[(seed+i)%2**32 for i in range(3)]
        info=z.read('mapinfo.txt').decode()
        for i,(tag,d) in enumerate(zip(tags,data)):
            wad=z.read('maps/'+tag+'.wad')
            light=z.read(f'lux027{i+1}.bin')
            assert d['map']==tag and d['floor']==i+1 and d['peace']==peace
            assert len(light)==4104 and light[:8]==tag.encode() and wad.count(tag.encode())>=2
            chunk=info.split(f'map "{tag}"')[1].split('}')[0]
            nxt=tags[i+1] if i<2 else 'EndTitle'
            assert 'nointermission' in chunk and f'next = "{nxt}"' in chunk
        print(seed,lang,peace,tags,flush=True)
    if seed==42 and peace:
        assert hashlib.sha256(create(seed,peace,lang)[0].read_bytes()).digest()==digest
env=dict(os.environ,MEL_QASAVE27='1',MEL_TRACE027='1',AUTO27='2',MEL_TEST010='prova027',ECWOLF_PROFILO='qa027save',SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',MEL_ROUTE=str(work/'save-'))
(work/'save-1.txt').write_text(''.join(f'{54+i%2} 9 0\n' for i in range(100)))
log=work/'savetest.log'
with log.open('w') as stream:
    subprocess.run(['timeout','-k','2','65','stdbuf','-oL','strumenti/spedizione027.sh','it','42','visita','avanzata','avanzata','wasd','--res','480','300'],stdout=stream,stderr=subprocess.STDOUT,env=env,check=True)
assert 'SAVE027_OK' in log.read_text()
print('SAVE027_OK')
