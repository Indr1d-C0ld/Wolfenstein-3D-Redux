from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'mod'))
from quartieri025 import *
from collections import Counter
import os
os.chdir(ROOT)
js="import {generate} from './005-generatore/genera.mjs';for(let i=0;i<1000;i++)console.log(JSON.stringify(generate(i)))"
stats=Counter()
with subprocess.Popen(['node','--input-type=module','-e',js],stdout=subprocess.PIPE) as proc:
    for i,line in enumerate(proc.stdout):
        m=json.loads(line)
        assert i==m['seed']
        a,b,d,rooms,stations=design(m,False)
        ap,bp,dp,rp,sp=design(m,True)
        assert (ap,dp,rp,sp)==(a,d,rooms,stations)
        enemies={*range(108,112),*range(116,120),*range(126,130)}
        assert bp==[0 if n in enemies else n for n in b]
        assert sum(n in enemies for n in b)==sum(e['type']=='enemy' for e in m['entities'])
        assert b.count(47)*10+b.count(551)*20==sum(e['amount'] for e in m['entities'] if e['type']=='health')
        assert sum(n-500 for n in b if 504<=n<=524)==sum(e['amount'] for e in m['entities'] if e['type']=='ammo')
        walls={q for r in rooms for q,n in r['props']}
        assert len(rooms)==16 and b.count(44)==0 and b.count(43)==1
        assert all(b.count(n)==1 for n in stations)
        assert all(b[p]==0 and q in walls for p,q in stations.values())
        assert all(''.join(m['tiles'])[q]=='#' for q in walls)
        assert all(sum(a[q+s] in range(108,112) for s in DIR)==1 for q in walls)
        def flood(keys,secret=True):
            allowed={108,109,110,111}
            if secret:allowed.update((90,91))
            if keys>0:allowed.update((92,93))
            if keys>1:allowed.update((94,95))
            q=[pos(m['spawn'])];seen=set(q)
            for cell in q:
                for s in DIR:
                    n=cell+s
                    if a[n] in allowed and n not in seen and n not in walls:
                        seen.add(n);q.append(n)
            return seen
        close=flood(0);first=flood(1);last=flood(2,False)
        assert {stations[800][0],stations[802][0],pos(m['key']),b.index(550)}<=close
        assert stations[801][0] not in close and stations[801][0] in first
        assert b.index(550) not in last and all(d['exit']+s not in first for s in DIR) and any(d['exit']+s in last for s in DIR)
        reachable=last|close
        assert all(p in reachable for p,n in enumerate(b) if n in enemies or n in (47,551) or 504<=n<=524), (i,[(p,n,a[p]) for p,n in enumerate(b) if p not in reachable and (n in enemies or n in (47,551) or 504<=n<=524)])
        for bonus in (False,True):assert route(m,a,d,stations,bonus)[-1][1]==54
        if i<10:assert design(m,False)==(a,b,d,rooms,stations)
        stats.update(r['theme'] for r in rooms)
    assert proc.wait()==0 and i==999
print('OK',i+1,stats)
