"""Refit existing solid furniture bays. Preserve mission and station cells."""
from propagazione034 import level,pack,struct,zipfile,json,sys
def furnish(a,b,m):
    slots=[]
    for room in m['rooms']:
        for entry in room['props']:
            p,k=entry
            if k not in (24,25,30,31,33,34,36,39,45,46,58,69) or b[p]!=k:continue
            if not any(108<=a[p+d]<=111 and b[p+d] not in (800,801,802) for d in (-64,64,-1,1)):continue
            slots.append((entry,room['theme']))
    choices=[(850,(58,46),('armeria','deposito','caserma')),
             (851,(39,30,31),('posto','infermeria','blocco')),
             (852,(24,58),('officina','caldaia','deposito')),
             (853,(36,45,25,46),('mensa','caserma','officina'))]
    made=[]
    for i in range(min(16,max(4,len(slots)//2))):
        kind,preferred,themes=choices[i%4]
        def score(item):
            (p,k),theme=item
            return (int(k in preferred)*2+int(theme in themes)*3,-sum(t==theme for _,_,t in made),-p)
        item=max(slots,key=score);slots.remove(item)
        (p,old),theme=item
        b[p]=item[0][1]=kind
        made.append((p,kind,theme))
    m['breakables']=made
def create(seed,peace,lang):
    src,tags=level(seed,peace,lang)
    with zipfile.ZipFile(src) as z:files={k:z.read(k) for k in z.namelist()}
    manifest=json.loads(files['spedizione.json'])
    for i,tag in enumerate(tags):
        w='maps/'+tag+'.wad'
        wad=bytearray(files[w])
        data=struct.unpack_from('<8192H',wad,46)
        b=list(data[4096:])
        furnish(data,b,manifest[i])
        struct.pack_into('<4096H',wad,46+8192,*b)
        files[w]=wad
    text=files['xlat/forge.txt'].rstrip()[:-1]
    for k,name in enumerate(('Crate35','Glass35','Drum35','Locker35'),850):
        text+=f'\n{{{k}, {name}, 0, 0, 0}}'.encode()
        files['decorate.txt']+=f'\nactor {name} : Barrel {{}}\n'.encode()
    files['xlat/forge.txt']=text+b'\n}\n'
    files['spedizione.json']=json.dumps(manifest,sort_keys=True)
    out=src.with_name(src.name.replace('fire034','scrap035'))
    pack(out,files)
    return out,tags
if __name__=='__main__':
    out,tags=create(int(sys.argv[1]),sys.argv[2]=='visita',sys.argv[3])
    print(tags[0],out)
