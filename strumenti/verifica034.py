"""Audit isolated engine profiles. Exclude the fully populated layout fixture."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
src=root/'.re/034'
for name,marker in [('wet','WET034_OK'),('visita','FIRE034_OK'),('save','SAVE034_OK'),('cache','CACHE034_OK'),('raidazione423med','WIN034 relics=7'),('skipvisita421med','WIN034 relics=0')]:
    log=(src/(name+'.log')).read_text()
    assert marker in log and 'MISSING016' not in log,name
    events=re.findall('AWARD34 (\\d+)',log)
    assert len(set(events))==len(events),name
for log in ['palette','maps']:
    assert (src/(log+'.log')).stat().st_size>0
ids=set()
for profile in ('probevisita','probewet','probecache','save','-raidazione423med','-skipvisita421med'):
    ids.update(int(p.stem) for p in (src/('album-qa034'+profile)).glob('*.unlocked'))
assert ids==set(range(1,61)),sorted(set(range(1,61))-ids)
print('60/60 unlock conditions reached across controlled profiles, including synthetic setups')
