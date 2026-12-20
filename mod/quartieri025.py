"""Fit themed rooms to the rotated 005 graph. Original floor cells remain walkable."""
from converti import *
from random import Random
from turno010 import pack
from stanze024 import level24
# Wall, accent, solid props. Use only native wall numbers without triggers.
styles={
 'armeria':(12,43,[802,69,39,58]),'caldaia':(17,37,[800,24,803,58]),
 'cisterna':(8,24,[801,33,31,34]),'tesoreria':(42,33,[39,35,30]),
 'ascensore':(15,37,[24,58,39]),'blocco':(35,43,[39,69,24]),
 'caserma':(12,1,[45,804,46]),'deposito':(44,12,[58,24,46]),
 'infermeria':(48,33,[33,45,36]),'mensa':(12,17,[804,25,58]),
 'officina':(17,15,[803,58,24]),'posto':(1,35,[39,30,58])}
def design(m,peace):
    tiles,actors,doors=geometry(m,False)
    g=''.join(m['tiles']);rng=Random(m['seed']+25000000000)
    rooms=[];stations={};occupied=set()
    locks={l[k] for l in m['links'] if l['tile']=='D' for k in ('from','to')}
    assert len(locks)==2
    actors[pos(m['objective'])]=0
    for r in m['rooms']:
        ident=r['id'];role=r['role']
        x,y,w,h=[r[k] for k in ('x','y','w','h')]
        cells=[i+j*64 for i in range(x,x+w) for j in range(y,y+h)]
        center=x+w//2+64*(y+h//2)
        theme={'start':'armeria','secret':'tesoreria','exit':'ascensore','objective':'cisterna'}.get(role)
        if pos(m['key']) in cells:theme='caldaia'
        if ident in locks:theme='blocco'
        if not theme:
            if role=='guard':theme=rng.choice(['posto','caserma','officina'])
            else:theme=rng.choice(['infermeria','mensa','deposito'])
        base,accent,props=styles[theme]
        edges=[];spots=[]
        for p in cells:
            if g[p]!='.':continue
            if actors[p]==23:
                actors[p]=rng.choice([23,805]) if theme=='cisterna' else rng.choice([27,38,67]) if theme in ('caldaia','mensa','officina') else 27
            if actors[p]==108:
                dx,dy=center%64-p%64,center//64-p//64
                facing=(0 if dx>0 else 2) if abs(dx)>abs(dy) else (1 if dy<0 else 3)
                actors[p]=(116 if theme=='cisterna' else 126 if theme=='blocco' else 108)+facing
            for d in DIR:
                q=p+d
                if g[q]!='#' or q in occupied:continue
                if not (1<=q%64<=62 and 1<=q//64<=62):continue
                edges.append(q)
                if all(g[q+s]=='#' for s in DIR if s!=-d) and actors[p] in (0,27,23,805,38,67):
                    spots.append((p,q))
        rng.shuffle(spots)
        for q in edges:tiles[q]=accent if rng.randrange(9)==0 else base
        placed=[]
        for prop in props:
            choice=next(((p,q) for p,q in spots if q not in occupied and all(q+s not in occupied for s in DIR)),None)
            if choice is None:break
            p,q=choice
            occupied.add(q);tiles[q]=tiles[p];actors[q]=prop
            placed.append([q,prop])
            if prop in (800,801,802):
                actors[p]=0
                stations[prop]=(p,q)
                for s in DIR:
                    if g[q+s]=='#':tiles[q+s]=accent
        # Supplies stay in their source room. In the mess, split the 20 HP kit into two meals.
        if theme=='mensa':
            med=next((p for p in cells if actors[p]==551),None)
            seat=next((p for p in cells if actors[p]==0 and tiles[p] in range(108,112) and p not in [v[0] for v in stations.values()]),None)
            if med is not None and seat is not None:actors[med]=actors[seat]=47
        if theme=='infermeria':
            for p in cells:
                if actors[p]==27:actors[p]=37
        rooms.append(dict(id=ident,theme=theme,props=placed))
    if peace:
        actors=[0 if 108<=n<=111 or 116<=n<=119 or 126<=n<=129 else n for n in actors]
    assert set(stations)=={800,801,802}
    return tiles,actors,doors,rooms,stations
def route(m,a,doors,stations,bonus=False):
    here=pos(m['spawn']);result=[]
    allowed={108,109,110,111}
    solid={q for _,q in stations.values()}
    # Only cells in the original floor plan may be entered.
    grid=''.join(m['tiles'])
    def walk(to):
        nonlocal here
        queue=[here];prev={here:None}
        for p in queue:
            if p==to:break
            for s in DIR:
                q=p+s
                if q not in prev and grid[q] not in '#X' and a[q] in allowed and q not in solid:
                    queue.append(q);prev[q]=p
        assert to in prev,(m['seed'],here,to)
        path=[];p=to
        while p!=here:path.append(p);p=prev[p]
        for q in reversed(path):result.append((q,a[q] if a[q]<100 else 0))
        here=to
    def use(n):
        p,q=stations[n];walk(p);result.append((q,n))
    use(802);use(800);walk(pos(m['key']))
    if bonus:
        allowed.update([90,91]);walk(next(pos(e) for e in m['entities'] if e['type']=='reward'))
    allowed.update([92,93]);use(801);walk(pos(m['objective']))
    allowed.update([94,95,54]);walk(doors['exit'])
    return result
def generate(seed,peace,lang):
    src=ROOT/'005-generatore'
    with tempfile.TemporaryDirectory(dir=ROOT/'.re') as temp:
        subprocess.run(['node',src/'genera.mjs','--seed',str(seed),'--out',temp],check=True,stdout=subprocess.DEVNULL)
        path=Path(temp)/'mappa.json'
        subprocess.run(['node',src/'valida.mjs',path],check=True,stdout=subprocess.DEVNULL)
        m=json.loads(path.read_text())
    tag='Q'+hashlib.sha256(pathbytes(m)+bytes([peace])).hexdigest()[:7].upper()
    files=resources(m,peace,lang,tag)
    a,b,doors,rooms,stations=design(m,peace)
    name='maps/'+tag+'.wad'
    wad=bytearray(files[name]);struct.pack_into('<8192H',wad,46,*a,*b);files[name]=wad
    files['melux.bin']=tag.encode()+bytes(255 if t==54 else 1 if n==27 else 2 if n in (37,803,804) else 0 for t,n in zip(a,b))
    lab=level24(lang)
    files['decorate.txt']+=lab['decorate.txt']
    files['xlat/forge.txt']=files['xlat/forge.txt'].rstrip()[:-1]+lab['xlat/forge.txt'].split('things {')[1]
    files['mapinfo.txt']=files['mapinfo.txt'].replace('"MFLOOR"','"#666666"').replace('"MROOF"','"#383838"')
    for f in ['textures/MSECRET.png','textures/MBOX.png']:files.pop(f,None)
    files['xlat/forge.txt']=files['xlat/forge.txt'].replace('MSECRET','DOOR1_1').replace('MBOX','WOOD1')
    data=json.loads(files['melchior.json']);data.update(rooms=rooms,stations=stations,version='025')
    files['melchior.json']=json.dumps(data,sort_keys=True)
    out=ROOT/'mod/pk3'/f'{tag}-{lang}.pk3'
    pack(out,files)
    return out,m,a,doors,stations
def pathbytes(m):return json.dumps(m,sort_keys=True).encode()
if __name__=='__main__':
    seed=int(sys.argv[1]);assert 0<=seed<=4294967295
    print(generate(seed,sys.argv[2]=='visita',sys.argv[3])[0])
