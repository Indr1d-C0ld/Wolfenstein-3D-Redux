from blackout033 import build,pack,struct,zipfile,json,sys
def mats(a,b,banks):
    for s in banks:
        cells=[s[k]-s['direction'] for k in ('lever','valve')]
        assert all(not b[q] and a[q] in (108,109) for q in cells)
        for q in cells:b[q]=842
        s['mats']=cells
def cache34(a,b,meta):
    if meta['floor']!=3:return
    prize=b.index(550)
    area=[prize]
    for p in area:
        for d in (-64,-1,1,64):
            q=p+d
            if q not in area and 108<=a[q]<=111 and b[q] in (0,822,841,842,840,830,831,832):area.append(q)
    q=next(p for p in area if b[p]==0)
    b[q]=51
    meta['raid']['cache']=q
def level(seed,peace,lang):
    src,tags=build(seed,peace,lang)
    with zipfile.ZipFile(src) as z:files={k:z.read(k) for k in z.namelist()}
    manifest=json.loads(files['spedizione.json'])
    for i,tag in enumerate(tags):
        w='maps/'+tag+'.wad'
        wad=bytearray(files[w])
        data=struct.unpack_from('<8192H',wad,46)
        b=list(data[4096:])
        mats(data,b,manifest[i]['banks'])
        cache34(data,b,manifest[i])
        struct.pack_into('<4096H',wad,46+8192,*b)
        files[w]=wad
    files['xlat/forge.txt']=files['xlat/forge.txt'].rstrip()[:-1]+b'\n{842, Mat34, 0, 0, 0}\n}\n'
    files['decorate.txt']+=b'\nactor Mat34 : Puddle {}\n'
    files['spedizione.json']=json.dumps(manifest,sort_keys=True)
    out=src.with_name(src.name.replace('black033','fire034'))
    pack(out,files)
    return out,tags
if __name__=='__main__':
    out,tags=level(int(sys.argv[1]),sys.argv[2]=='visita',sys.argv[3])
    print(tags[0],out)
