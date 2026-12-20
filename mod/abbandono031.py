"""Non-solid environmental actors. Original item and enemy cells stay occupied."""
from impianto030 import D,dist,plant,ROOT,pack,json,zipfile,sys,struct
names=['Vent31','Arc31','Leak31']
def dress(a,b,lux,m):
    points={}
    motors=[]
    forbidden={p for p,t in enumerate(a) if 90<=t<=95 or t==54}
    forbidden.update(p for pair in m['stations'].values() for p in pair)
    start=next(p for p,t in enumerate(b) if 19<=t<=22)
    facing=(-64,1,64,-1)[b[start]-19]
    def place(p,k):
        if p in forbidden or b[p] or not 108<=a[p]<=111:return False
        if any(dist(p,q)<3 for q in points):return False
        points[p]=k;b[p]=830+k
        return True
    # Give the entrance a visible fault where the sight line permits.
    for i in [3,2,4,1]:
        p=start+i*facing
        if not 0<p<4096:continue
        if all(108<=a[start+j*facing]<=111 for j in range(1,i+1)) and place(p,1):break
    # The player uses NESW rotation in gamemap_planes, unlike monster angles.
    side=1 if abs(facing)==64 else 64
    for offset in (-2,2):
        p=start+facing*2+side*offset
        if not 0<p<4096 or dist(start,p)!=4:continue
        if all(108<=a[start+facing*j]<=111 for j in (1,2)) and 108<=a[start+2*facing+side*(offset//2)]<=111 and place(p,0):break
    for route in m['service']:
        for p in route[1:-1]:
            if place(p,(m['floor']+len(points))%3):break
    for t,k in [(55,2),(57,0),(58,1),(56,1)]:
        candidates=[]
        for p,tile in enumerate(a):
            if tile!=t:continue
            for d in D:
                q=p+d
                if not 0<=q<4096 or dist(p,q)!=1 or not 108<=a[q]<=111:continue
                if t==56:motors.append(q)
                if t==58:lux[8+q]=4
                if not b[q]:candidates.append(q)
        for q in sorted(candidates,key=lambda p:(dist(p,start),p)):
            if list(points.values()).count(k)>=6:break
            place(q,k)
    for k in range(3):
        if k not in points.values():
            for p in range(65,4031):
                if place(p,k):break
    assert set(points.values())=={0,1,2}
    m['faults']=[[p,names[k]] for p,k in points.items()]
    m['motors']=sorted(set(motors))
    src=bytearray(4096)
    for p in motors:src[p]=4
    for p,k in points.items():src[p]=k+1
    return src
def abandon(seed,peace,lang):
    src,tags=plant(seed,peace,lang)
    with zipfile.ZipFile(src) as z:files={k:z.read(k) for k in z.namelist()}
    manifest=json.loads(files['spedizione.json'])
    for i,tag in enumerate(tags):
        w='maps/'+tag+'.wad';l=f'lux027{i+1}.bin'
        wad=bytearray(files[w]);lights=bytearray(files[l])
        a=struct.unpack_from('<4096H',wad,46)
        b=list(struct.unpack_from('<4096H',wad,46+8192))
        files[f'noise31{i+1}.bin']=tag.encode()+dress(a,b,lights,manifest[i])
        struct.pack_into('<4096H',wad,46+8192,*b)
        files[w]=wad;files[l]=lights
    x=files['xlat/forge.txt'].decode().rstrip()[:-1]
    for i,n in enumerate(names):
        x+=f'\n{{{830+i}, {n}, 0, 0, 0}}'
        files['decorate.txt']+=f'\nactor {n} : Puddle {{}}\n'.encode()
    files['xlat/forge.txt']=x+'\n}\n'
    files['spedizione.json']=json.dumps(manifest,sort_keys=True)
    out=src.with_name(src.name.replace('plant030','ruin031'))
    pack(out,files)
    return out,tags
if __name__=='__main__':
    out,tags=abandon(int(sys.argv[1]),sys.argv[2]=='visita',sys.argv[3])
    print(tags[0],out)
