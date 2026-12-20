"""Verify every sprite against the corresponding source, plus engine yaw coverage."""
import os,subprocess
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
os.chdir(root);sys.path.insert(0,str(root/'mod'))
from chiostro016 import *
from ritratti018 import work,bank,old,table,heroes
def verify():
    legal=set(map(tuple,palette))
    keep=checked=anchors=new=changed=0
    stats={c:[0,0] for c in heroes}
    with zipfile.ZipFile(old) as a,zipfile.ZipFile(bank) as z:
        assert len(set(z.namelist()))==len(z.namelist())==sum(v*t for _,_,v,t in table.values())
        for n,(kind,page,v,t) in table.items():
            for j in range(t):
                def name(i):return 'textures/'+slot(page,i,j)+'.png'
                ring=[];before=[]
                for i in range(v):
                    buf=z.read(name(i))
                    if n[:4] not in heroes:
                        assert a.read(name(i))==buf
                        keep+=1
                        continue
                    im=Image.open(io.BytesIO(buf))
                    assert im.size==(256,256) and im.mode=='RGBA'
                    assert all(c[3] in (0,255) and (not c[3] or c[:3] in legal) for _,c in im.getcolors(65536))
                    arr=np.asarray(im)
                    assert im.getbbox()
                    ring.append(arr)
                    if i%2:
                        new+=1
                        continue
                    prev=np.asarray(Image.open(io.BytesIO(a.read(name(i//2)))))
                    before.append(prev)
                    assert np.array_equal(arr[:,:,3],prev[:,:,3])
                    assert np.array_equal(arr[2::4,2::4],prev[2::4,2::4])
                    checked+=1
                    changed+=int(not np.array_equal(arr,prev))
                    if i%8==0 and j==0:
                        expected=source(n if v==1 else n[:5]+str(1+i//8))
                        assert np.array_equal(arr[2::4,2::4],np.asarray(expected)),(n,i,j)
                        anchors+=1
                if v==64:
                    assert len({m.tobytes() for m in ring})==64
                    for ii,seq in enumerate((before,ring)):
                        stats[n[:4]][ii]+=sum(cv2.norm(seq[idx-1],m,cv2.NORM_L1) for idx,m in enumerate(seq))/len(seq)
    print(checked,'sagome identiche',changed,'ritoccate',anchors,'WL6',new,'nuove',keep,'invariate',flush=True)
    for code,(a,b) in stats.items():
        print(code,'riduzione salto RGBA medio',round((1-b/a)*100,2),'%',flush=True)
        assert b<a
def angles_test(offset):
    tag,g=room(1)
    wad=g['maps/'+tag+'.wad']
    # Pair the 16 native headings with two groups of physical sight lines.
    plane=[0]*4096;plane[35*64+32]=19
    groups=[[] for _ in range(4)]
    for d in range(4,13):
        for x in range(-d//2+1,d//2+1):
            turn=math.atan2(-d,-x)*32/math.pi
            near=round(turn)
            if abs(turn-near)>.32:continue
            groups[near%4].append((32+x,35-d,near))
    for group in groups:
        assert len(group)>=8
        for num,(x,y,near) in enumerate(group[:8]):
            plane[y*64+x]=740+((near//4-num-offset)%16)
    struct.pack_into('<4096H',wad,8238,*plane)
    path=work/'views.pk3'
    pack(path,g)
    env=dict(os.environ,MEL_TRACE016='1',ECWOLF_PROFILO='qa018-view',SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',SHOT=str(work/f'view{offset}'))
    with (work/f'view{offset}.log').open('w') as stream:
        subprocess.run(['timeout','-k','3','40','env','LD_PRELOAD='+str(work/'ciclo.so'),'stdbuf','-oL','strumenti/ritratti018.sh','it','campagna','avanzata','--tedlevel',tag,'--file',path,'--res','960','600'],stdout=stream,stderr=subprocess.STDOUT,env=env,check=True)
    views={int(s.split()[2][4:6]) for s in (work/f'view{offset}.log').read_text().splitlines() if s.startswith('RESTORE GARD')}
    assert 'MISSING016' not in (work/f'view{offset}.log').read_text()
    return views
if __name__=='__main__':
    views=angles_test(0)|angles_test(8)
    print('ECWolf',len(views),'angoli',sorted(views),flush=True)
    assert views==set(range(64))
    verify()
