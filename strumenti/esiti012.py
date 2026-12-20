"""Strict event comparison. Frame-dependent render sampling is reported separately."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
work=root/'.re/012'
output=[]
for case in ['43-avanzata','73-avanzata','43-classica','43-avanzata-premio']:
    runs=[]
    for version in ('010','011','012'):
        key=version+'-'+case
        lines=(work/(key+'.log')).read_text().splitlines()
        assert 'Officina renderer: '+case.split('-')[1] in '\n'.join(lines)
        assert not any('missing rotations' in line or 'Invalid frame' in line for line in lines)
        events=[s for s in lines if s.startswith(('T010 ','USE ','STAT ','EXIT_OK'))]
        runs.append(events)
        assert events[-1].startswith('EXIT_OK') and 'tile=54' in events[-2],key
        stats=list(map(int,re.findall('[0-9]+',events[-1])))
        assert stats[1]>0 and stats[2]>=0 and 0<stats[3]<=stats[4]==17
        if version=='012':
            assert not any(re.match(r'DRAW \w+ (GARD[BCDE]|OFFI[BCDE]|SSWV[ABCD])',s) for s in lines),key
            assert any('DRAW TurnoGuard PGRD' in s for s in lines)
        if 'premio' in case:
            assert any(line.startswith('USE step=74 ') for line in events)
            drawn={s.split()[-1] for s in lines if s.startswith('DRAW ')}
            assert drawn
            output.append(f'{key} · texture distinte selezionate dal renderer {len(drawn)}')
    assert runs[0]==runs[1]==runs[2],case
    output.append(f'{case} · 010 = 011 = 012 · {len(events)} eventi · {events[-1]}')
summary='\n'.join(output)+'\n'
print(summary)
(root/'analisi/012-misure.txt').write_text(summary)
