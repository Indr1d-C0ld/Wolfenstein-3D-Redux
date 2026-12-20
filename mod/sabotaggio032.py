"""Install recessed switchgear without moving a single tile of passable space."""
from abbandono031 import abandon,D,dist,ROOT,pack,json,zipfile,sys,struct
def install(a,b,m):
    spawn=next(i for i,t in enumerate(b) if 19<=t<=22)
    avoid=set(m['doors'].values())|{v for pair in m['stations'].values() for v in pair}
    free={p for p,t in enumerate(a) if t in (108,109) and not b[p] and p not in avoid}
    options=[]
    for p in sorted(free):
        for d in D:
            side=64//d
            face=[p,p-side,p+side]
            wall=[q+d for q in face]
            plate=p-2*d
            if not all(q in free and a[q]==a[p] for q in face+[plate,p-d]):continue
            if not all(1<=q%64<=62 and 1<=q//64<=62 and (1<=a[q]<=52 or 55<=a[q]<=58) for q in wall):continue
            if any(108<=a[q+k]<=111 for q in wall for k in D if k!=-d):continue
            if any(dist(q,v)<2 for q in wall for v in avoid):continue
            score=dist(p,spawn)
            options.append((score,wall,plate,p,d))
    banks=[]
    for _,wall,plate,p,d in sorted(options):
        if any(dist(plate,s['plate'])<10 or dist(p,s['front'])<9 for s in banks):continue
        if b[plate] or any(a[q]>=59 for q in wall):continue
        for j,q in enumerate(wall):a[q]=59+j
        b[plate]=840
        banks.append(dict(panel=wall[0],lever=wall[1],valve=wall[2],plate=plate,front=p,direction=d))
        if len(banks)==8:break
    assert banks,m['seed']
    m['banks']=banks
    return bytes([len(banks)])+b''.join(struct.pack('<4H',s['panel'],s['lever'],s['valve'],s['plate']) for s in banks)
def factory(seed,peace,lang):
    src,tags=abandon(seed,peace,lang)
    with zipfile.ZipFile(src) as z:files={k:z.read(k) for k in z.namelist()}
    manifest=json.loads(files['spedizione.json'])
    for i,tag in enumerate(tags):
        w='maps/'+tag+'.wad'
        wad=bytearray(files[w])
        data=struct.unpack_from('<8192H',wad,46)
        a,b=list(data[:4096]),list(data[4096:])
        files[f'bank032{i+1}.bin']=tag.encode()+install(a,b,manifest[i])
        struct.pack_into('<8192H',wad,46,*a,*b)
        files[w]=wad
    tiles=''
    for i,key in enumerate(['PWR32','SW32','VAL32']):
        tiles+=f'tile {59+i} {{'+''.join(f'texture{d} = "{key}";' for d in ['east','west','south','north'])+'}\n'
    x=files['xlat/forge.txt'].decode().replace('tiles {','tiles {\n'+tiles)
    files['xlat/forge.txt']=x.rstrip()[:-1]+'\n{840, Grate32, 0, 0, 0}\n}\n'
    files['decorate.txt']+=b'\nactor Grate32 : Puddle {}\n'
    files['spedizione.json']=json.dumps(manifest,sort_keys=True)
    out=src.with_name(src.name.replace('ruin031','bank032'))
    pack(out,files)
    return out,tags
if __name__=='__main__':
    out,tags=factory(int(sys.argv[1]),sys.argv[2]=='visita',sys.argv[3])
    print(tags[0],out)
