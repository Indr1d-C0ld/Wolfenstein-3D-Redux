"""Find shorter routes strictly inside existing, gate-free components."""
from rottami035 import create,pack,struct,zipfile,json,sys
from impianto030 import D,dist
from collections import deque
def routes(a,b,m):
    floor={p for p,t in enumerate(a) if 108<=t<=111}
    denied={p for r in m['rooms'] for p,k in r['props']}
    walk={p for p in floor-denied if 108<=a[p]<=111}
    reserve=set(m['doors'].values())|denied|{p for s in m['stations'].values() for p in s}|{a.index(54)}
    reserve.update(p for p,t in enumerate(a) if 59<=t<=61)
    safe={p for p,t in enumerate(a) if (1<=t<=52 or 55<=t<=58) and 1<p%64<62 and 1<p//64<62 and not b[p]}
    for p in reserve:
        safe.difference_update(p+d for d in (0,*D))
    ends={};clear=set()
    for p in sorted(safe):
        adj=[p+d for d in D if p+d in floor]
        if not adj:clear.add(p)
        elif len(adj)==1 and adj[0] in walk and a[adj[0]] in (108,109) and b[adj[0]] in (0,23,27,37,38,67,805):ends[p]=adj[0]
    paths=[];used=set()
    # Try short cuts first. A route must save at least two steps even before enemies move.
    for start in sorted(ends,key=lambda p:(p*2654435761+m['seed']*97471)&0xffffffff):
        if start in used:continue
        u=ends[start];todo=deque([[start]]);seen={start};cost={}
        while todo:
            path=todo.popleft();p=path[-1]
            if p!=start and p in ends:
                v=ends[p]
                if len(path)<3 or a[u]!=a[v] or u==v:continue
                if not cost:
                    q=[u];cost[u]=0
                    for w in q:
                        for d in D:
                            z=w+d
                            if z in walk and z not in cost:cost[z]=cost[w]+1;q.append(z)
                if cost.get(v,0)<len(path)+3:continue
                paths.append([u]+path+[v])
                for w in path:used.update(w+d for d in (0,*D))
                break
            if len(path)>=12:continue
            for d in D:
                z=p+d
                if z not in seen and z not in used and (z in clear or z in ends):
                    seen.add(z);todo.append(path+[z])
        if len(paths)==3:break
    return paths
def install36(a,b,m):
    paths=routes(a,b,m)
    assert paths,m['seed']
    for path in paths:
        for p in path[1:-1]:a[p]=a[path[0]]
        a[path[1]]=62
        a[path[-2]]=63
    m['breaches']=paths
    return bytes([len(paths)])+b''.join(struct.pack('<4H',path[1],path[0],path[-2],path[-1]) for path in paths)
def generate(seed,peace,lang):
    src,tags=create(seed,peace,lang)
    with zipfile.ZipFile(src) as z:files={k:z.read(k) for k in z.namelist()}
    manifest=json.loads(files['spedizione.json'])
    for i,tag in enumerate(tags):
        w='maps/'+tag+'.wad'
        wad=bytearray(files[w])
        data=struct.unpack_from('<8192H',wad,46)
        a=list(data[:4096])
        files[f'cut036{i+1}.bin']=tag.encode()+install36(a,data[4096:],manifest[i])
        struct.pack_into('<4096H',wad,46,*a)
        files[w]=wad
    tiles=''
    for i,key in enumerate(['WALL36','DOOR36'],62):
        tiles+=f'tile {i} {{'+''.join(f'texture{d} = "{key}";' for d in ['east','west','south','north'])+'}\n'
    files['xlat/forge.txt']=files['xlat/forge.txt'].replace(b'tiles {',b'tiles {\n'+tiles.encode())
    files['spedizione.json']=json.dumps(manifest,sort_keys=True)
    out=src.with_name(src.name.replace('scrap035','cut036'))
    files['decorate.txt']+=b'\nactor Rubble36 : Puddle {}\nactor Scrap36 : Puddle {}\n'
    pack(out,files)
    return out,tags
if __name__=='__main__':
    out,tags=generate(int(sys.argv[1]),sys.argv[2]=='visita',sys.argv[3])
    print(tags[0],out)
