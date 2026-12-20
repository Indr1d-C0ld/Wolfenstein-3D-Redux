"""Verifica separata dei percorsi nel formato convertito e dei fotogrammi nativi."""
from pathlib import Path
import json,sys,subprocess,hashlib,zipfile,struct
from PIL import Image
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from converti import geometry,pos,DIR
def check(m):
    tiles,b,doors=geometry(m,True)
    start,key,obj,end=map(lambda k:pos(m[k]),['spawn','key','objective','exit'])
    reward=next(pos(o) for o in m['entities'] if o['type']=='reward')
    assert b[start] in range(19,23) and b[obj]==44 and b[key]==43 and b[reward]==550
    assert tiles[end]==54 and 108 not in tiles[:64]
    def reach(keys=False,silver=False,secret=False):
        allowed={108,109,110,111}
        if keys:allowed.update([92,93])
        if silver:allowed.update([94,95])
        if secret:allowed.update([90,91])
        q=[start];visited={start}
        for p in q:
            for d in DIR:
                n=p+d
                if n not in visited and tiles[n] in allowed:
                    visited.add(n);q.append(n)
        return visited
    closed=reach(); bonus=reach(secret=True); gold=reach(True); both=reach(True,True)
    assert key in closed and obj not in bonus and reward in bonus and reward not in both
    assert obj in gold and all(end+d not in gold for d in DIR) and any(end+d in both for d in DIR)
    assert len(both|bonus)==sum(t in {90,91,92,93,94,95,108,109,110,111} for t in tiles)
if __name__=='__main__':
    js="import {generate} from './005-generatore/genera.mjs';for(let i=0;i<1000;i++)console.log(JSON.stringify(generate(i)))"
    with subprocess.Popen(['node','--input-type=module','-e',js],cwd=root,stdout=subprocess.PIPE) as p:
        for i,line in enumerate(p.stdout):
            m=json.loads(line)
            assert m['seed']==i
            check(m)
        assert p.wait()==0 and i==999
    print('1000/1000 griglie convertite. Confermati i due vincoli di chiave, il premio facoltativo e il percorso al comando di uscita.')
    pal=(root/'.re/run/lab/gamepal.dac').read_bytes()
    colors=set(zip(*[iter(v*255//63 for v in pal)]*3))
    for seed,lang,mode in [(42,'it',True),(43,'en',False)]:
        folder=root/f'.re/film-{seed}'
        log=(folder/'log').read_text()
        title=('Officina ' if lang=='it' else 'Foundry ')+str(seed)
        tag=next(s.split(' - ')[0] for s in log.splitlines() if s.endswith(' - '+title))
        path=root/'mod/pk3'/f'{tag}-{lang}.pk3'
        with zipfile.ZipFile(path) as z:
            assert z.testzip() is None
            meta=json.loads(z.read('melchior.json'))
            assert meta['peace']==mode and meta['seed']==seed
            level=z.read(f'maps/{tag}.wad')
            assert level[12:18]==b'WDC3.1'
            m=json.loads((root/f'005-generatore/esempi/{seed}/mappa.json').read_text())
            a,b,_=geometry(m,mode)
            assert struct.unpack_from('<8192H',level,46)==tuple(a+b)
            assert (108 in b)!=mode
        phases=set()
        for i in range(12):
            im=Image.open(folder/f'frame-{i:02}.bmp').convert('RGB')
            assert im.size==(640,400) and all(c in colors for _,c in im.getcolors(100000))
            phases.add(im.crop((16,8,624,225)).tobytes())
        assert len(phases)>=6
        print(title,path.name,len(phases),'fasi osservate, 12 fotogrammi, zero pixel fuori palette.',hashlib.sha256(path.read_bytes()).hexdigest())
