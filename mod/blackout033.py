"""Add two walkable, connected spills along each panel's service trench."""
from sabotaggio032 import factory,pack,struct,zipfile,json,sys
def spills(a,b,banks):
    for s in banks:
        p=s['front']
        cells=[p-s['direction'],p]
        assert all(not b[q] and a[q] in (108,109) for q in cells)
        for q in cells:b[q]=841
        s['fuel']=cells
def build(seed,peace,lang):
    src,tags=factory(seed,peace,lang)
    with zipfile.ZipFile(src) as z:files={k:z.read(k) for k in z.namelist()}
    manifest=json.loads(files['spedizione.json'])
    for i,tag in enumerate(tags):
        w='maps/'+tag+'.wad'
        wad=bytearray(files[w])
        data=struct.unpack_from('<8192H',wad,46)
        b=list(data[4096:])
        spills(data,b,manifest[i]['banks'])
        struct.pack_into('<4096H',wad,46+8192,*b)
        files[w]=wad
    files['xlat/forge.txt']=files['xlat/forge.txt'].rstrip()[:-1]+b'\n{841, Fuel33, 0, 0, 0}\n}\n'
    files['decorate.txt']+=b'\nactor Fuel33 : Puddle {}\n'
    files['spedizione.json']=json.dumps(manifest,sort_keys=True)
    out=src.with_name(src.name.replace('bank032','black033'))
    pack(out,files)
    return out,tags
if __name__=='__main__':
    out,tags=build(int(sys.argv[1]),sys.argv[2]=='visita',sys.argv[3])
    print(tags[0],out)
