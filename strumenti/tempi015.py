"""Compare native and packaged DECORATE action schedules in half units."""
from prova015 import *
def timeline(src):
    result=[]
    tick=0
    for line in src:
        p=line.split(maxsplit=3)
        if len(p)<3:
            result.append((tick,line))
            if line.endswith(':'):tick=0
            continue
        action=p[3].removeprefix('bright ') if len(p)>3 else ''
        for letter in p[1]:
            ticks=int(float(p[2])*2)
            if 'A_Chase' in action:
                prefix,thinker=action.split('A_Chase',1)
                if prefix.strip()!='NOP':result.append((tick,prefix.strip()))
                for i in range(ticks):result.append((tick+i,'A_Chase'+thinker))
            elif action:result.append((tick,action))
            tick+=ticks
    return result
with zipfile.ZipFile(dest/'campagna015.pk3') as z:
    text=z.read('decorate.txt').decode()
    for k,name in enumerate(originals):
        section=text.split('actor Restored'+name+' : ')[1].split(' States\n {\n')[1].split(' }')[0]
        actual=timeline([line.strip() for line in section.splitlines()])
        assert actual==timeline(native(k)),name
        print(name,len(actual),'riferimenti temporali coincidenti')
