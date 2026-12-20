from pathlib import Path
import collections
root=Path(__file__).resolve().parents[1]
work=root/'.re/022'
caps={'Guard':4,'Officer':5,'WolfensteinSS':12,'Mutant':6}
for case in ['guard','officer','heavy','mutant','cover','ally','wall','yard']:
    buf=(work/(case+'.log')).read_text()
    assert 'END022' in buf
    seen={}
    events=collections.Counter()
    for r in buf.splitlines():
        if not r.startswith('T22 '):continue
        _,tick,who,role,event,m,*_=r.split()
        mag=int(m[5:])
        events[event]+=1
        assert 0<=mag<=caps[role]
        old=seen.get(who,caps[role])
        if event in ('shot','suppress-shot'):assert mag==old-1
        elif event=='loaded':assert old==0 and mag==caps[role]
        elif event.startswith('reload-'):assert mag==0
        else:assert mag==old
        seen[who]=mag
    assert not events['dry']
    if case in ('guard','officer','heavy','mutant'):
        assert events['loaded']>0
        assert {int(x.split()[2]) for x in buf.splitlines() if x.startswith('VISIBLE022')}==set(range(6))
    if case=='guard':assert 'SAVE022 ok' in buf
    if case=='wall':assert not events['shot'] and not events['suppress-shot']
    if case=='cover':assert events['reload-cover'] and events['loaded']
    if case=='ally':assert len(seen)==2 and all(events[k] for k in ['lane-block','flank-step','flank-end','suppress-shot'])
    if case=='yard':assert len(seen)==3 and events['reload-cover']
    print(case,'OK',dict(events))
