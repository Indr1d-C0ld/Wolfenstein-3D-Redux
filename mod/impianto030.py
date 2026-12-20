"""Connect existing sectors by dry service passages on the same side of all gates."""
import sys,json,struct,zipfile,random
from collections import deque
from incursioni029 import raids,ROOT,pack
D=(-64,-1,1,64)
def dist(a,b):return abs(a%64-b%64)+abs(a//64-b//64)
def sector(p):return p%64//16+4*(p//1024)
def passages(a,b,meta):
    rng=random.Random(meta['seed']+30000000000)
    floors={p for p,t in enumerate(a) if 108<=t<=111}
    walls={p for p,t in enumerate(a) if 1<=t<=52 and 1<p%64<62 and 1<p//64<62}
    for p in list(meta['doors'].values())+[q for pair in meta['stations'].values() for q in pair]:
        walls.difference_update(p+i+j for i in D+(0,) for j in D+(0,))
    # Work inside the existing passable component, excluding all solid recesses.
    walk={p for p in floors if a[p] in (108,109) and b[p] not in (800,801,802,803,804,69,39,58,24,33,31,34,35,30,45,46,36,25)}
    groups={}
    for s in sorted(walk):
        if s in groups:continue
        queue=[s];groups[s]=s
        for p in queue:
            for d in D:
                q=p+d
                if q in walk and q not in groups:groups[q]=s;queue.append(q)
    clear=set();ends={}
    for p in sorted(walls):
        adj=[p+d for d in D if p+d in floors]
        if not adj:clear.add(p)
        elif len(adj)==1 and adj[0] in groups and b[adj[0]] in (0,27,23,38,67,805):ends[p]=adj[0]
    # Meet on a partition or route through a void. Each path is separated by masonry.
    starts=list(ends);rng.shuffle(starts)
    taken=set();paths=[]
    for limit in (9,5):
        for start in starts:
            if len(paths)>=3:return paths
            if start in taken:continue
            u=ends[start];todo=deque([[start]]);seen={start}
            while todo:
                path=todo.popleft();p=path[-1]
                if p!=start and p in ends:
                    v=ends[p]
                    if groups[v]==groups[u] and sector(u)!=sector(v) and dist(u,v)>=limit and len(path)<=dist(u,v)+4:
                        paths.append([u]+path+[v])
                        for z in path:
                            taken.update(z+s for s in D+(0,))
                        break
                    continue
                if len(path)>=20:continue
                for d in D:
                    q=p+d
                    if q not in seen and q not in taken and (q in clear or q in ends):
                        seen.add(q);todo.append(path+[q])
    return paths

def fit(a,b,lights,meta):
    paths=passages(a,b,meta)
    rng=random.Random(meta['seed']+800001)
    for path in paths:
        for p in path[1:-1]:a[p]=a[path[0]]
    # Reserve every axis before widening so two nearby bays cannot meet.
    for path in paths:
        # Broaden the central bay without opening other walls.
        cells=set(path[1:-1])
        for p in path[3:-3]:
            for d in D:
                q=p+d
                if not 1<=a[q]<=52:continue
                if all(q+s in cells or 1<=a[q+s]<=52 for s in D):
                    a[q]=a[p];cells.add(q);break
        for p in sorted(cells):
            for d in D:
                if 1<=a[p+d]<=52:a[p+d]=rng.choice((55,55,56,57))
        for p in path[2:-1:6]:
            lights[8+p]=3
            if not b[p]:b[p]=37
    # Match the wall modules to the equipment. Preserve exits and secret door jambs.
    themes={'armeria':(55,56,58),'caldaia':(55,57,58),'cisterna':(55,56,57),
            'officina':(55,56,58),'deposito':(55,56),'relay':(56,58),
            'command':(56,57),'blocco':(55,56),'infirmary':(56,58)}
    anchors={}
    for room in meta['rooms']:
        for q,_ in room['props']:anchors[sector(q)]=room['theme']
    for p in range(65,4031):
        if not 1<=a[p]<=52:continue
        near=[p+d for d in D if 108<=a[p+d]<=111]
        if not near:continue
        q=near[0];theme=anchors.get(sector(q))
        if theme not in themes or rng.randrange(100)>32:continue
        a[p]=rng.choice(themes[theme])
        if a[p]==58 and not lights[8+q]:lights[8+q]=3
    for p in range(65,4031):
        if b[p] in (800,801,802):
            for d in D:
                if 1<=a[p+d]<=52:a[p+d]=57 if b[p]==800 else 55
        if b[p] in (19,20,21,22):
            lights[8+p]=3
            d=(1,-64,-1,64)[b[p]-19]
            q=p
            while 108<=a[q]<=111:q+=d
            if 1<=a[q]<=52:
                a[q]=56
                for s in (-64//abs(d),64//abs(d)):
                    if 1<=a[q+s]<=52:a[q+s]=55 if s<0 else 58
    # Give equipment breathing room. Ordinary cladding between machines.
    for p in range(65,4031):
        if not 55<=a[p]<=58:continue
        side=[a[p-1],a[p-64]]
        if a[p] in side or (a[p] in (55,56,57) and any(t in (55,56,57) for t in side)):
            a[p]=17 if a[p]==55 else 1 if a[p]==57 else 15
    meta['service']=paths
    return paths

def plant(seed,peace,lang):
    src,tags=raids(seed,peace,lang)
    with zipfile.ZipFile(src) as z:files={k:z.read(k) for k in z.namelist()}
    manifest=json.loads(files['spedizione.json'])
    for i,tag in enumerate(tags):
        w='maps/'+tag+'.wad';l=f'lux027{i+1}.bin'
        wad=bytearray(files[w]);lights=bytearray(files[l])
        planes=struct.unpack_from('<8192H',wad,46)
        a,b=list(planes[:4096]),list(planes[4096:])
        fit(a,b,lights,manifest[i])
        struct.pack_into('<8192H',wad,46,*a,*b)
        files[w]=wad;files[l]=lights
    files['spedizione.json']=json.dumps(manifest,sort_keys=True)
    x=files['xlat/forge.txt'].decode()
    tiles=''
    for i in range(4):
        tiles+=f'tile {55+i} {{'+''.join(f'texture{d} = "IND30{i}";' for d in ['east','west','south','north'])+'}\n'
    files['xlat/forge.txt']=x.replace('tiles {','tiles {\n'+tiles)
    out=src.with_name(src.name.replace('raid029','plant030'))
    pack(out,files)
    return out,tags
if __name__=='__main__':
    out,tags=plant(int(sys.argv[1]),sys.argv[2]=='visita',sys.argv[3])
    print(tags[0],out)
