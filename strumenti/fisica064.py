"""Gli arredi e le macerie che la fisica fa rotolare: nuvole di punti con le tinte dei quadri (data/serie/solidi.pnt, distribuibile).

  fisica064.py            rende ciò che manca e scrive il file

Formato OFP1, tutto little endian: quanti solidi; poi per ognuno nome (24 byte), quanti materiali, quanti punti, centro e mezze misure (6 float, in
unità), i materiali (9 float di luce, 11 toni RGB), i punti (x y z in 256esimi di unità, normale in 127esimi, materiale, tono, riparo: 12 byte)."""
from pathlib import Path
import os,struct,subprocess,tempfile
import numpy as np
import scalo057 as sc
o=sc.o
SCALO_RAMPE=list(o.RAMPE)
import cisterne056 as ci
qui=Path(__file__).resolve().parent;radice=qui.parent
ROVINE={3:'fusto',4:'tavola',5:'piantana',6:'lampadario',10:'alberello',13:'spighe',14:'giara',15:'tavolo',18:'armatura',24:'branda',25:'vaso',37:'botte',41:'stendardo',47:'stufa',48:'lance',542:'anta',
        600:'barile',601:'mattoni',602:'mattone',603:'sasso',604:'scaglia',605:'asse',606:'scheggia',607:'lamiera',608:'rocchio',609:'cassetta'}
SCALO={520:'panca',521:'valigie',522:'carrello',525:'lampione'};CISTERNE={503:'bombole',504:'scafandro',507:'boa',511:'remi'}
# luce: di base, diretta, dal cielo, di contro, riflesso, durezza del riflesso; quanto pesano le strisce lucide, il tono proprio e il riparo
OPACO=(.13,.52,.16,.09,0,1,0,1,1);LUCI={1:(.09,.30,.11,.13,.30,30,.7,1,1),2:(.12,.32,.12,.15,.40,30,1,1,1),3:(.12,.32,.12,.15,.40,30,1,1,1),4:(.20,.34,.12,.12,.45,24,.9,1,1),5:(.20,.34,.12,.12,.45,24,.9,1,1),30:(.20,.34,.12,.12,.45,24,.9,1,1),
 6:(.12,.42,.13,.10,.45,40,.6,1,1),7:(.12,.42,.13,.10,.45,40,.6,1,1),8:(.18,.44,.13,.12,.50,60,.35,1,1),24:(.18,.44,.13,.12,.50,60,.35,1,1),22:(.90,0,0,0,0,1,0,0,0),23:(.70,0,0,0,0,1,0,0,0),21:(.30,0,.20,0,.5,30,0,1,1),
 37:(.12,.42,.13,.10,.30,30,.5,1,1),40:(.13,.42,.13,.11,.25,34,.45,1,1),41:(.13,.42,.13,.11,.25,34,.45,1,1),42:(.10,.30,.12,.14,.40,22,.7,1,1),47:(.8,.1,0,0,0,1,0,0,0)}
def rampe(k):
    if k in SCALO or k==542:
        r=list(SCALO_RAMPE);r+=[None]*(48-len(r))
        for i,v in sc.TINTE_ARREDI.items():r[i]=v
        return r
    if k in CISTERNE:return list(ci.o.RAMPE)
    r=list(SCALO_RAMPE)
    if k==600:r[7]=o.rampa((24,4,4),(66,10,8),(112,18,14),(154,30,22),(196,56,38),(242,150,112))        # smalto rosso, meno acceso del vecchio barile
    return r
def nuvole():
    with tempfile.TemporaryDirectory() as d:
        d=Path(d);lavori=[]
        for i,(modo,quali) in enumerate((('ROVINE',ROVINE),('SCALO',SCALO),('CISTERNE',CISTERNE))):
            lavori.append((subprocess.Popen(['g++','-std=c++20','-O3','-march=native','-ffast-math','-w',f'-D{modo}','-o',d/f'b{i}',qui/'punti064.cpp','-pthread']),d/f'b{i}',d/f'o{i}',quali))
        for p,b,u,quali in lavori:
            assert p.wait()==0;subprocess.run([b,u,str(max(2,(os.cpu_count() or 4)//3)),*map(str,quali)],check=True,stdout=subprocess.DEVNULL);dati=u.read_bytes();q=0
            while q<len(dati):
                k,n=struct.unpack_from('<2i',dati,q);q+=8;yield k,quali[k],np.frombuffer(dati,np.dtype([('p','<i2',3),('n','i1',3),('m','u1'),('t','u1'),('r','u1')]),n,q).copy();q+=12*n
def scrivi(via):
    fuori=[]
    for k,nome,g in nuvole():
        assert len(g),nome;r=rampe(k);mat=[int(m) for m in np.unique(g['m']) if r[m] is not None] if True else [];manca=set(np.unique(g['m']).tolist())-set(mat);assert not manca,(nome,manca)
        g['m']=np.searchsorted(mat,g['m']);p=g['p']/256.;a,b=p.min(0),p.max(0)
        t=nome.encode().ljust(24,b'\0')+struct.pack('<2I6f',len(mat),len(g),*((a+b)/2),*((b-a)/2))
        for m in mat:t+=struct.pack('<9f',*LUCI.get(m,OPACO))+np.asarray(r[m]).round().clip(0,255).astype('uint8').reshape(11,3).tobytes()
        fuori.append(t+g.tobytes());print(f'{nome:12}{len(g):7} punti {len(mat)} materiali  mezze {np.round((b-a)/2,1)} centro {np.round((a+b)/2,1)}')
    via.write_bytes(b'OFP1'+struct.pack('<I',len(fuori))+b''.join(fuori));print(via.relative_to(radice),len(fuori),'solidi',via.stat().st_size//1024,'KiB')
if __name__=='__main__':scrivi(radice/'data/serie/solidi.pnt')
