"""Insert a walk through the nearest new passage and back without teleportation."""
import json,struct,zipfile
from impianto030 import fit,D
from incursioni029 import wing
from quartieri025 import design
def detour(m,steps,i):
    a,b,doors,rooms,stations=design(m,True)
    data=dict(seed=m['seed'],peace=True,rooms=rooms,stations=stations,doors=doors)
    wad=bytearray(46)+struct.pack('<8192H',*a,*b)
    lights=bytearray(4104)
    wing(wad,lights,data,i)
    plane=struct.unpack_from('<8192H',wad,46)
    a,b=list(plane[:4096]),list(plane[4096:])
    old=a[:]
    paths=fit(a,b,lights,data)
    stops={q:j for j,(q,k) in reversed(list(enumerate(steps))) if not k}
    choices=[]
    for path in paths:
        for way in (path,path[::-1]):
            queue=[way[0]];prev={way[0]:None}
            for p in queue:
                if p in stops:
                    route=[p]
                    while prev[route[-1]] is not None:route.append(prev[route[-1]])
                    route+=way[1:]
                    choices.append((len(route),stops[p],route,way))
                    break
                for d in D:
                    q=p+d
                    if q not in prev and 108<=old[q]<=111 and b[q] not in (800,801,802,803,804,69,39,58,24,33,31,34,35,30,45,46,36,25):
                        queue.append(q);prev[q]=p
    _,j,walk,way=min(choices)
    print('SERVICE',m['seed'],way,'step',j+1,flush=True)
    return steps[:j+1]+[(q,0) for q in walk[1:]+walk[-2::-1]]+steps[j+1:]
