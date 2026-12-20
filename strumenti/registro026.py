"""Visualize real room events from the local ECWolf trace. No interpolated movement."""
from pathlib import Path
import json,re,zipfile,struct,sys
root=Path(__file__).resolve().parents[1]
log=Path(sys.argv[1]) if len(sys.argv)>1 else root/'.re/026/route43.log'
text=log.read_text()
package=re.search(r'/(Q[A-F0-9]{7}-(?:it|en)\.pk3),',text)[1]
with zipfile.ZipFile(root/'mod/pk3'/package) as z:
    data=json.loads(z.read('melchior.json'))
    floor=struct.unpack_from('<4096H',z.read('maps/'+data['map']+'.wad'),46)
events=[]
for match in re.finditer(r'^W26 (\d+) (\w+) r\d+ (\d+),(\d+) -> r\d+ (\d+),(\d+) pressure=(\d+)',text,re.M):
    tick,kind,*nums=match.groups()
    if kind not in ['patrol','respond']:events.append([int(tick),kind,*map(int,nums)])
assert events
s=(root/'strumenti/registro026.html').read_text()
s=s.replace('SEED026',str(data['seed'])).replace('EVENTS026',json.dumps(events)).replace('FLOOR026',json.dumps(floor))
(root/f"analisi/026-eventi-{data['seed']}.html").write_text(s)
