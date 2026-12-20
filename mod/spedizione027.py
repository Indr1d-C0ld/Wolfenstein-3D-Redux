"""One local PK3 with three procedural maps, distinct lighting and a common ruleset."""
from quartieri025 import generate,ROOT,pack,json,zipfile,sys
def create(seed,peace,lang):
    if not 0<=seed<=4294967295 or lang not in ('it','en'):raise ValueError('seed/lang')
    seeds=[(seed+i)%2**32 for i in range(3)]
    files={};info=[];tags=[];manifest=[]
    for i,n in enumerate(seeds):
        path,*_=generate(n,peace,lang)
        with zipfile.ZipFile(path) as z:
            meta=json.loads(z.read('melchior.json'))
            old=meta['map'];tag='Q'+str(i+1)+old[2:]
            tags.append(tag)
            if not i:
                files={k:z.read(k) for k in z.namelist() if not k.startswith('maps/') and k not in ('melux.bin','mapinfo.txt','melchior.json')}
            files['maps/'+tag+'.wad']=z.read('maps/'+old+'.wad').replace(old.encode(),tag.encode())
            files[f'lux027{i+1}.bin']=tag.encode()+z.read('melux.bin')[8:]
            meta.update(map=tag,floor=i+1);manifest.append(meta)
            desc=z.read('mapinfo.txt').decode().replace(old,tag).replace('floornumber = 1',f'floornumber = {i+1}\n nointermission')
            info.append(desc)
    files['mapinfo.txt']='\n'.join(desc.replace('EndTitle',nextmap) for desc,nextmap in zip(info,tags[1:]+['EndTitle']))
    files['spedizione.json']=json.dumps(manifest,sort_keys=True)
    path=ROOT/'mod/pk3'/f"run027-{seed}-{'peace' if peace else 'combat'}-{lang}.pk3"
    pack(path,files)
    return path,tags
if __name__=='__main__':
    out,tags=create(int(sys.argv[1]),sys.argv[2]=='visita',sys.argv[3])
    print(tags[0],out)
