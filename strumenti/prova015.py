"""Offline asset checks and ECWolf render probe. Only the test executable logs draw calls."""
import os,sys,shlex,subprocess,struct,io,zipfile,concurrent.futures
from pathlib import Path
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/'mod'))
from bestiario015 import *
build=root/'.re/build010'
def compile_probe():
    commands=subprocess.check_output(['ninja','-t','commands','ecwolf'],cwd=build,text=True).splitlines()
    link=shlex.split(next(c for c in commands if ' -o ecwolf ' in c).split(' && ')[1])
    src=root/'.re/ecwolf010/src/r_sprites.cpp'
    target='const double dyScale = (height/256.0)*FIXED2FLOAT(actor->scaleY);'
    code=src.read_text()
    assert target in code
    copy=work/src.name
    copy.write_text('#include <set>\n#include <string>\n'+code.replace(target,r'''static std::set<std::string> seen;
    if(seen.insert(tex->Name.GetChars()).second)
        printf("RENDER %s %s\n",actor->GetClass()->GetName().GetChars(),tex->Name.GetChars());
    '''+target,1))
    c=shlex.split(next(c for c in commands if c.endswith(' -c '+str(src))))
    obj=c[c.index('-o')+1]
    new=str(work/'r_sprites.o')
    subprocess.run(c[:c.index('-MD')]+['-I'+str(src.parent),'-c',str(copy),'-o',new],cwd=build,check=True)
    link[link.index(obj)]=new
    link[link.index('-o')+1]='prova015'
    subprocess.run(link,cwd=build,check=True)
    inc=root/'.re/sysroot/usr/include'
    capture=work/'ciclo.c'
    capture.write_text((root/'strumenti/ciclo.c').read_text().replace('4200','5700'))
    subprocess.run(['cc','-shared','-fPIC','-I'+str(inc),'-I'+str(inc/'SDL2'),'-I'+str(inc/'x86_64-linux-gnu'),capture,'-ldl','-o',work/'ciclo.so'],check=True)

def check():
    palette=set(zip(*[iter(v*255//63 for v in Path('.re/run/lab/gamepal.dac').read_bytes())]*3))
    with zipfile.ZipFile(bank) as z:
        assert len(z.namelist())==sum(counts)*16
        for k,code in enumerate(codes):
            rows=[set() for _ in angles]
            for f in range(counts[k]):
                angleset=set()
                for i,angle in enumerate(angles):
                    data=z.read('sprites/'+key(k,f).replace(' ','')+angle+'.png')
                    assert b'grAb'+struct.pack('>ii',128,255) in data
                    im=Image.open(io.BytesIO(data))
                    assert im.mode=='RGBA' and im.size==(256,256)
                    assert all(c[3] in (0,255) and (not c[3] or c[:3] in palette) for _,c in im.getcolors(65536))
                    l,t,r,b=im.getbbox()
                    assert l>0 and t>0 and r<256,(code,f,angle,im.getbbox())
                    pixels=im.tobytes()
                    angleset.add(pixels)
                    if f<min(24,counts[k]):rows[i].add(hash(pixels))
                assert len(angleset)==16,(code,f,len(angleset))
            print(code,counts[k]*16,'PNG, 16 viste, fasi distinte per vista',min(map(len,rows)),flush=True)
            assert min(map(len,rows))==min(24,counts[k])

def test(case):
    lang='en' if case%2 else 'it'
    name=f'test{case:02}'
    style='classica' if case%2 else 'avanzata'
    env=dict(os.environ,MEL_BUILD='010',MEL_TEST010='prova015',MEL_GRAFICA=style,ECWOLF_PROFILO='qa015-'+name,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',SHOT=str(work/name))
    if case<17:
        tag,g=room(lang,case,True)
        path=work/(name+'.pk3')
        pack(path,g)
        cmd=['strumenti/bestiario015.sh',lang,'campagna',style,'--tedlevel',tag,'--file',path]
    elif case<23:cmd=['strumenti/bestiario015.sh',lang,str(case-17),style]
    else:cmd=['strumenti/bestiario015.sh',lang,'campagna',style,'--tedlevel','MAP01']
    for p in work.glob(name+'-??.bmp'):p.unlink()
    log=work/(name+'.log')
    with log.open('w') as stream:
        subprocess.run(['timeout','-k','3','45','env','LD_PRELOAD='+str(work/'ciclo.so'),*cmd,'--res','640','400'],stdout=stream,stderr=subprocess.STDOUT,env=env,check=True)
    text=log.read_text()
    assert 'missing rotations' not in text and 'Invalid frame' not in text
    assert len(list(work.glob(name+'-??.bmp')))==12,name
    seen=[s.split()[1:] for s in text.splitlines() if s.startswith('RENDER ')]
    if case<17:
        expected='Restored'+originals[case]
        assert any(who==expected for who,sprite in seen),(name,expected,seen[:5])
    elif case<23:
        for k in groups[case-17]:
            assert len({sprite for who,sprite in seen if who=='Study'+originals[k]})>=2,(name,k,seen[:4])
    else:assert 'MAP01 -' in text and 'RENDER RestoredDeadGuard V14BX' in text
    print(name,originals[case] if case<17 else 'sala' if case<23 else 'MAP01',len(seen),'sprite osservati',flush=True)

if __name__=='__main__':
    compile_probe()
    with concurrent.futures.ThreadPoolExecutor(5) as pool:
        jobs=[pool.submit(test,i) for i in range(24)]
        check()
        for job in jobs:job.result()
