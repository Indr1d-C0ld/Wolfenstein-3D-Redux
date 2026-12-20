from pathlib import Path
import sys,os,subprocess
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/'mod'))
from quartieri025 import generate,route
folder=root/'.re/034'
mode=sys.argv[1] if len(sys.argv)>1 else 'visita'
seed=int(sys.argv[2]) if len(sys.argv)>2 else 42
key=sys.argv[3] if len(sys.argv)>3 else '1'
bonus=not os.getenv("SKIP029")
name=os.getenv("LABEL029","")+("raid" if bonus else "skip")+mode+str(seed)+key+('med' if os.getenv('MEL_MEDIC27') else '')
for i in range(3):
    _,m,a,d,s=generate((seed+i)%2**32,mode=='visita','it')
    steps=route(m,a,d,s,bonus)
    if mode=="visita":
        from devia030 import detour
        steps=detour(m,steps,i)
    (folder/f'{name}-{i+1}.txt').write_text(''.join(f'{q%64} {q//64} {act}\n' for q,act in steps))
env=dict(os.environ,MEL_TRACE034="1",MEL_TRACE031="1",MEL_TRACE030="1",MEL_TRACE029="1",MEL_TRACE028="1",MEL_TRACE027='1',AUTO27=key,MEL_TEST010='prova034',ECWOLF_PROFILO='qa034-'+name,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',MEL_ROUTE=str(folder/(name+'-')),MEL_MOBILE026='1')
log=folder/(name+'.log')
with log.open('w') as stream:
    result=subprocess.run(['timeout','-k','3','440','stdbuf','-oL','strumenti/propagazione034.sh',os.getenv('LANG029','it'),str(seed),mode,os.getenv('GFX029','avanzata'),'avanzata','wasd','--res','480','300'],stdout=stream,stderr=subprocess.STDOUT,env=env)
text=log.read_text()
print(result.returncode,text.splitlines()[-1])
assert result.returncode==0 and 'WIN034' in text and text.count('RUN27 enter')==3 and text.count('RUN27 train')>=2
assert text.count('RUN27 deal')+text.count('RUN27 decline')==3
assert text.count('BAG28 fit')==1
if mode=='azione' and key=='3':
    import re
    hits=[int(end)-int(base) for base,end in re.findall(r'BAG28 hit gun=2 base=(\d+) final=(\d+)',text)]
    assert 2 in hits and 4 in hits
assert text.count('RAID29 won')==(3 if bonus else 0)
assert ('WIN034 relics=7' if bonus else 'WIN034 relics=0') in text
if mode=='azione':assert text.count('RAID29 guard=')==3
