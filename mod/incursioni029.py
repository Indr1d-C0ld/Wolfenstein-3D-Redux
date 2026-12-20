"""Optional wings on the secret side of S. Keep the 027 campaign intact."""
import struct
from spedizione027 import create,ROOT,pack,json,zipfile,sys

def wing(wad,lights,meta,i):
    planes=struct.unpack_from('<8192H',wad,46)
    a,b=list(planes[:4096]),list(planes[4096:])
    prize=b.index(550)
    area={prize}
    queue=[prize]
    for p in queue:
        for d in (-1,1,-64,64):
            q=p+d
            if q not in area and 108<=a[q]<=111:
                area.add(q);queue.append(q)
    assert len(area)<300 and any(a[p+d] in (90,91) for p in area for d in (-1,1,-64,64))
    props=next(r for r in meta['rooms'] if r['theme']=='tesoreria')
    name,wall,furniture,lum=[
        ('infirmary',48,[33,45,36],1),
        ('relay',17,[803,58,24],2),
        ('command',35,[39,69,30],1)][i]
    props['theme']=name
    for j,pair in enumerate(props['props']):
        q=pair[0]
        assert q in area
        pair[1]=b[q]=furniture[j%3]
    for p in sorted(area):
        for d in (-1,1,-64,64):
            q=p+d
            if a[q] in (42,33):a[q]=wall
    free_cells=sorted(p for p in area if b[p]==0)
    def distance(p):return abs(p%64-prize%64)+abs(p//64-prize//64)
    guard=min(free_cells,key=lambda p:(abs(distance(p)-3),p))
    if not meta['peace']:b[guard]=820+i
    lights[prize+8]=lum
    for p in area:
        if b[p]==803:lights[p+8]=2
    meta["cost"]=0
    meta['raid']=dict(target=prize,guard=None if meta['peace'] else guard,theme=name)
    struct.pack_into('<8192H',wad,46,*a,*b)
    return bytes([prize%64,prize//64,int(not meta['peace'])])

def raids(seed,peace,lang):
    src,tags=create(seed,peace,lang)
    with zipfile.ZipFile(src) as z:files={k:z.read(k) for k in z.namelist()}
    manifest=json.loads(files['spedizione.json'])
    for i,tag in enumerate(tags):
        w='maps/'+tag+'.wad';l=f'lux027{i+1}.bin'
        wad=bytearray(files[w]);lights=bytearray(files[l])
        files[f'raid029{i+1}.bin']=tag.encode()+wing(wad,lights,manifest[i],i)
        files[w]=wad;files[l]=lights
    files['spedizione.json']=json.dumps(manifest,sort_keys=True)
    x=files['xlat/forge.txt'].decode().rstrip()[:-1]
    dec=files['decorate.txt'].decode()
    start=dec.index('actor MelCache : CustomInventory')
    end=dec.index('\n}',start)+2
    files['decorate.txt']=dec[:start]+'actor MelCache : ChestofJewels {}\n'+dec[end:]
    for i,(name,base,hp,speed) in enumerate([('Scout29','Officer',85,6),('Major29','Officer',115,7),('Chief29','WolfensteinSS',195,4)]):
        x+=f'\n{{{820+i}, {name}, 0, AMBUSH, 0}}'
        files['decorate.txt']+=f'\nactor {name} : {base}\n{{\n health {hp}\n speed 1, {speed}\n points {750+i*250}\n}}\n'
    files['xlat/forge.txt']=x+'\n}\n'
    out=src.with_name(src.name.replace('run027','raid029'))
    pack(out,files)
    return out,tags

if __name__=='__main__':
    out,tags=raids(int(sys.argv[1]),sys.argv[2]=='visita',sys.argv[3])
    print(tags[0],out)
