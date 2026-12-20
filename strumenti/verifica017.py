"""Verify every sprite against the corresponding source, plus engine yaw coverage."""
import os,subprocess
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
os.chdir(root);sys.path.insert(0,str(root/'mod'))
from chiostro016 import *
from incisione017 import work,bank,old
def verify():
    count=anchors=0
    legal=set(map(tuple,palette))
    changed=other=0
    with zipfile.ZipFile(old) as a,zipfile.ZipFile(bank) as z:
        assert set(a.namelist())==set(z.namelist())
        assert len(z.namelist())==sum(r[2]*r[3] for r in table.values())
        for n,(kind,id_,views,phases) in table.items():
            motion=set()
            directions=[set() for _ in range(phases)]
            for i in range(views):
                for t in range(phases):
                    data=z.read('textures/'+slot(id_,i,t)+'.png')
                    orig=a.read('textures/'+slot(id_,i,t)+'.png')
                    if kind!=2:
                        assert orig==data
                        other+=1
                        continue
                    prev=np.asarray(Image.open(io.BytesIO(orig)))
                    im=Image.open(io.BytesIO(data))
                    assert im.size==(256,256) and im.mode=='RGBA'
                    assert all(c[3] in (0,255) and (not c[3] or c[:3] in legal) for _,c in im.getcolors(65536))
                    assert np.array_equal(prev[:,:,3],np.asarray(im)[:,:,3])
                    assert np.array_equal(prev[2::4,2::4],np.asarray(im)[2::4,2::4])
                    changed+=int(not np.array_equal(prev,np.asarray(im)))
                    count+=1
                    motion.add(data)
                    directions[t].add(data)
                    if i%4==0 and t==0:
                        expected=source(n if views==1 else n[:5]+str(1+i//4))
                        assert np.array_equal(np.asarray(im)[2::4,2::4],np.asarray(expected)),(n,i,t)
                        assert np.array_equal(np.asarray(im)[:,:,3],repeat(np.asarray(expected)[:,:,3]))
                        anchors+=int(t==0)
            if views==32:assert all(len(a)==32 for a in directions),(n,list(map(len,directions)))
    print(count,'PNG VGA',anchors,'originali recuperabili pixel per pixel',changed,'modificati',other,'invariati',flush=True)
def angles_test():
    tag,g=room(1)
    wad=g['maps/'+tag+'.wad']
    # Pair the 16 native headings with two groups of physical sight lines.
    plane=[0]*4096;plane[35*64+32]=19
    even=[];odd=[]
    for d in range(4,13):
        for x in range(-d//2+1,d//2+1):
            turn=math.atan2(-d,-x)*16/math.pi
            near=round(turn)
            if abs(turn-near)>.32:continue
            (odd if near%2 else even).append((32+x,35-d,near))
    for group in (even,odd):
        assert len(group)>=16
        for num,(x,y,near) in enumerate(group[:16]):
            plane[y*64+x]=740+((near//2-num)%16)
    struct.pack_into('<4096H',wad,8238,*plane)
    path=work/'views.pk3'
    pack(path,g)
    env=dict(os.environ,MEL_TRACE016='1',ECWOLF_PROFILO='qa017-view',SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',SHOT=str(work/'view'))
    with (work/'view.log').open('w') as stream:
        subprocess.run(['timeout','-k','3','40','env','LD_PRELOAD='+str(work/'ciclo.so'),'stdbuf','-oL','strumenti/incisione017.sh','it','campagna','avanzata','--tedlevel',tag,'--file',path,'--res','960','600'],stdout=stream,stderr=subprocess.STDOUT,env=env,check=True)
    views={int(s.split()[2][4:6]) for s in (work/'view.log').read_text().splitlines() if s.startswith('RESTORE GARD')}
    print('ECWolf',len(views),'angoli',sorted(views),flush=True)
    assert len(views)==32
if __name__=='__main__':
    verify()
    angles_test()
