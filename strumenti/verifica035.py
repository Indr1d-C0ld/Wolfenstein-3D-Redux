"""Audit the local QA run without changing the player's profile."""
from pathlib import Path
import shlex
root=Path(__file__).resolve().parents[1]
src=root/'.re/035'
for line in (root/'strumenti/gioca.sh').read_text().splitlines():
    if 'labels=(' in line:assert len(shlex.split(line.split('labels=(')[1][:-1]))==38
for name,marker in [('visita','BREAK035_OK'),('catena','CHAIN035_OK'),('save','SAVE035_OK'),('skipvisita421med','WIN035 relics=0'),('maps','OK 1000 maps'),('palette','OK 116 RGBA')]:
    log=(src/(name+'.log')).read_text()
    assert marker in log and 'MISSING016' not in log,name
    if name=='visita':
        assert log.count('OPEN35 tile=')==1 and 'SCAR35 p=1236' in log
        assert 'WALK35 tick=87 passed=0' in log and 'WALK35 tick=120 passed=1' in log
        for key in ['SHARD35','CHIP35','FLAKE35','BOOM35']:assert 'RESTORE '+key in log,key
    if name=='catena':assert log.count('BLAST35 p=')==2
assert any('WIN035 relics=7' in log.read_text() for log in src.glob('*raidazione423med.log'))
print('OK native probes, collision, scar, chain, save, campaign, maps, palette, menu')
