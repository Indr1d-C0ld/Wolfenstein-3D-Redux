"""Use native WL6 actors in both the squad yard and the 43 mission."""
from turno010 import ROOT,dest,level,pack,struct
work=ROOT/'.re/022'
work.mkdir(exist_ok=True,parents=True)
def arena(lang='it',kind='yard'):
    tag,g=level(lang,kind!='mission','' if kind in ('yard','mission') else 'guard')
    wad=g['maps/'+tag+'.wad']
    for i in range(4096):
        off=8238+2*i
        n=struct.unpack_from('<H',wad,off)[0]
        if 700<=n<=723:struct.pack_into('<H',wad,off,{70:108,71:116,72:126}[n//10]+n%10)
    def put(x,y,n,base=8238):struct.pack_into('<H',wad,base+2*(y*64+x),n)
    if kind=='yard':
        put(32,34,50);put(31,34,49);put(33,34,49)
    elif kind!='mission':
        put(32,27,{'officer':119,'heavy':129,'mutant':219}.get(kind,111))
        if kind=='cover':
            for x in (31,33):put(x,29,53,46)
        if kind=='wall':
            for x in range(23,42):put(x,30,53,46)
        if kind=='ally':put(32,30,111)
    g['mapinfo.txt']=g['mapinfo.txt'].replace(' 010',' 022')
    return tag,g
if __name__=='__main__':
    for lang in ('it','en'):
        for what in ('yard','mission'):
            tag,g=arena(lang,what)
            pack(dest/f'022-{what}-{lang}.pk3',g)
