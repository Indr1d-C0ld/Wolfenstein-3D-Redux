"""wolf.piano.v1 -> ECWolf, coordinate e orientamenti WDC3.1."""
import json,struct,hashlib,subprocess,sys,tempfile,zipfile,argparse
from pathlib import Path
from collections import deque
import officina
ROOT=Path(__file__).resolve().parents[1]
def pos(o):return o['x']+64*o['y']
DIR=[-64,1,64,-1]
def require(ok,msg):
    if not ok: raise ValueError(msg)
def geometry(m,peace):
    g=''.join(m['tiles'])
    start,key,obj,end=map(lambda k:pos(m[k]),['spawn','key','objective','exit'])
    gold,secret=g.index('D'),g.index('S')
    def axis(p):
        return [i for i in [1,64] if g[p-i]==g[p+i]=='#' and g[p-64//i]==g[p+64//i]=='.']
    def fill(block):
        seen={start}; q=deque(seen)
        while q:
            for d in DIR:
                n=q[0]+d
                if n not in seen and n not in block and g[n] not in '#X':
                    q.append(n);seen.add(n)
            q.popleft()
        return seen
    occupied={pos(o) for o in m['entities']}|{key,start,obj,end}
    # Cerca una sezione stretta fra obiettivo e uscita, libera da entita'.
    silver=None
    for d in DIR:
        for k in range(1,17):
            n=obj+d*k
            if g[n]!='.':break
            if n in occupied or not axis(n):continue
            zone=fill({n})
            if end not in zone and obj in zone and key in zone:
                silver=n;break
        if silver is not None:break
    require(silver is not None,'Nessuna soglia libera dopo obiettivo')
    zones=[fill({gold,secret,silver}),fill({secret,silver}),fill({secret})]
    reward=next(pos(o) for o in m['entities'] if o['type']=='reward')
    require(key in zones[0] and obj not in zones[0] and obj in zones[1] and end in zones[2] and reward not in zones[2],'Sequenza non valida')
    tiles=[]; actors=[0]*4096
    for p,c in enumerate(g):
        x,y=p%64,p//64
        if c=='#':
            h=(x*31+y*11+m['seed'])%17
            t=51 if h in (1,9) else 52 if h==5 else 50
        elif c=='X':t=53
        else:t=next((108+i for i,z in enumerate(zones) if p in z),111)
        tiles.append(t)
    for p,base in [(secret,90),(gold,92),(silver,94)]:
        require(len(axis(p))==1,'Stipiti mancanti')
        tiles[p]=base+int(axis(p)[0]==1)
    tiles[end]=54
    # Segnale direttamente visibile dall'ingresso.
    d=DIR['NESW'.index(m['spawn']['dir'])]
    n=start+d
    while g[n]=='.':n+=d
    if tiles[n] in (50,51,52):
        tiles[n]=51
        for side in (-64//abs(d),64//abs(d)):
            if 0<=n+side<4096 and tiles[n+side]==51: tiles[n+side]=52
    actors[start]=19+'NESW'.index(m['spawn']['dir'])
    actors[key]=43;actors[obj]=44
    for o in m['entities']:
        p=pos(o);kind=o['type']
        if kind=='ammo':
            require(o['amount'] in [4,5,6,7,8,24],'Quantita munizioni non prevista')
            actors[p]=500+o['amount']
        elif kind=='health':
            require(o['amount'] in (10,20),'Cura non prevista')
            actors[p]=47 if o['amount']==10 else 551
        else: actors[p]={'reward':550,'enemy':0 if peace else 108,'decor':23,'light':27}[kind]
    # Un punto luce attraversabile nelle sale senza lampade del generatore.
    for room in m['rooms']:
        cells=[64*y+x for y in range(room['y'],room['y']+room['h'])
               for x in range(room['x'],room['x']+room['w'])]
        if any(actors[p]==27 for p in cells): continue
        cx=room['x']+room['w']//2
        cy=room['y']+room['h']//2
        if room['role']=='start':
            cx,cy=m['spawn']['x']+2*(d if abs(d)==1 else 0),m['spawn']['y']+2*(d//64 if abs(d)==64 else 0)
            if abs(d)==64: cx+=1
            else: cy+=1
        free=[p for p in cells if tiles[p] in (108,109,110,111) and p not in occupied]
        if free:
            lamp=min(free,key=lambda p:(p%64-cx)**2+(p//64-cy)**2)
            actors[lamp]=27
    return tiles,actors,{'gold':gold,'silver':silver,'secret':secret,'exit':end}
def resources(m,peace,lang,tag):
    a,b,doors=geometry(m,peace)
    title=('Officina' if lang=='it' else 'Foundry')+' '+str(m['seed'])
    planes=struct.pack('<6sIHH16sHH12288H',b'WDC3.1',1,3,16,tag.encode(),64,64,*a,*b,*([0]*4096))
    wad=struct.pack('<4sII',b'PWAD',2,12+len(planes))+planes+struct.pack('<II8sII8s',12,0,tag.encode(),12,len(planes),b'PLANES')
    files=officina.assets()
    # MELUX associa le luci alla singola mappa. 255 esclude il terminale.
    flags=bytes(255 if tile==54 else 1 if actor==27 else 0 for tile,actor in zip(a,b))
    files['melux.bin']=tag.encode()+flags
    files['maps/'+tag+'.wad']=wad
    files['mapinfo.txt']=f'''map "{tag}" "{title}"
{{
 translator = "xlat/forge.txt"
 next = "EndTitle"
 floornumber = 1
 defaultfloor = "MFLOOR"
 defaultceiling = "MROOF"
 defaultlighting = 150
 defaultvisibility = 7.0
 music = "GETTHEM"
 par = 300
}}
'''
    x='include "$base"\ntiles {\n'
    for i,name in enumerate(['MBRICK','MPULSE0','MVENT0','MBOX','MEXIT0'],50):
        x+=f'tile {i} {{'+''.join(f'texture{d} = "{name}";' for d in ['east','west','south','north'])+'}\n'
    x+='trigger 54 { action = "Exit_Normal"; playeruse = true; }\n'
    for i in [90,91]:
        side=['north','south'] if i==91 else ['east','west']
        x+=f'tile {i} {{'+''.join(f'texture{d} = "MSECRET";' for d in side)+'}\n'
        x+=f'trigger {i} {{ secret = true; monsteruse = false; }}\n'
    for i in [92,93,94,95]:
        x+=f'trigger {i} {{ monsteruse = false; }}\n'
    x+='}\nthings {\n'
    dec=''
    for qty in [4,5,6,7,8,24]:
        x+=f'{{{500+qty}, MelClip{qty}, 0, 0, 0}}\n'
        dec+=f'actor MelClip{qty} : Clip {{ inventory.amount {qty} }}\n'
    dec+='actor MelCare : Medikit { inventory.amount 20 }\n'
    x+='{551, MelCare, 0, 0, 0}\n{550, MelCache, 0, 0, 0}\n}\n'
    cost=m['config']['costAmmo']
    dec+=f'''actor MelCache : CustomInventory
{{
 inventory.pickupsound "treasure/bible/pickup"
 states
 {{
 Spawn:
  JEWL A -1 bright
  stop
 Pickup:
  TNT1 A 0 A_JumpIfInventory("Clip", {cost}, "Purchase")
  fail
 Purchase:
  TNT1 A 0 A_TakeInventory("Clip", {cost})
  TNT1 A 0 A_GiveInventory("ChestofJewels", 1000)
  stop
 }}
}}
'''
    files['xlat/forge.txt']=x
    files['decorate.txt']=dec
    files['melchior.json']=json.dumps(dict(seed=m['seed'],map=tag,peace=peace,cost=cost,doors=doors,generator=m['generator'],sha256=hashlib.sha256(json.dumps(m,sort_keys=True,separators=(',',':')).encode()).hexdigest()),sort_keys=True)
    return files
def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('input',help='seme numerico oppure percorso mappa.json')
    parser.add_argument('--lang',choices=['it','en'],default='it')
    parser.add_argument('--combat',action='store_true')
    parser.add_argument('--out',type=Path,default=ROOT/'mod/pk3')
    args=parser.parse_args()
    with tempfile.TemporaryDirectory(dir=ROOT/'.re') as temp:
        path=Path(args.input).resolve()
        src=ROOT/'005-generatore'
        if args.input.isdecimal():
            subprocess.run(['node',src/'genera.mjs','--seed',args.input,'--out',temp],check=True,stdout=subprocess.DEVNULL)
            path=Path(temp)/'mappa.json'
        data=path.read_bytes()
        copy=Path(temp)/'input.json';copy.write_bytes(data)
        subprocess.run(['node',src/'valida.mjs',copy],check=True,stdout=subprocess.DEVNULL)
        m=json.loads(data)
        tag='F'+hashlib.sha256(data+bytes([args.combat])).hexdigest()[:7].upper()
        files=resources(m,not args.combat,args.lang,tag)
        args.out.mkdir(parents=True,exist_ok=True)
        out=args.out/f"{tag}-{args.lang}.pk3"
        with tempfile.TemporaryDirectory(dir=args.out) as folder:
            tmp=Path(folder)/'build.pk3'
            with zipfile.ZipFile(tmp,'w') as z:
                for name,content in sorted(files.items()):
                    z.writestr(zipfile.ZipInfo(name),content,compress_type=zipfile.ZIP_DEFLATED)
            if not out.exists() or out.read_bytes()!=tmp.read_bytes():
                tmp.replace(out)
        print(out.resolve())
if __name__=='__main__':
    try: main()
    except (ValueError,OSError,subprocess.CalledProcessError) as err:
        sys.exit(str(err))
