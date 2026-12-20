"""Offline inspection of the three compiled WADs, with optional spoilers."""
import json,struct,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(z,m):
    raw=z.read('maps/'+m['map']+'.wad')
    a=struct.unpack_from('<4096H',raw,46)
    b=struct.unpack_from('<4096H',raw,46+8192)
    return {i for i,t in enumerate(a) if t in range(108,112)},b
with zipfile.ZipFile(root/'mod/pk3/plant030-42-combat-it.pk3') as z,zipfile.ZipFile(root/'mod/pk3/raid029-42-combat-it.pk3') as old:
    plans=[]
    for m in json.loads(z.read('spedizione.json')):
        cells,b=read(z,m);base,_=read(old,m)
        plans.append(dict(seed=m['seed'],floor=sorted(base),new=sorted(cells-base),doors=list(m['doors'].values()),
                          spawn=next(i for i,t in enumerate(b) if 19<=t<=22),routes=m['service'],
                          machine=[q for _,q in m['stations'].values()],goal=m['raid']['target']))
page="""<!doctype html><html lang="it"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Officina 030 · Planimetrie</title>
<style>
*{box-sizing:border-box}body{margin:auto;max-width:1080px;padding:4vw;background:#101519;color:#f5f2e7;font:17px/1.5 system-ui}
main{display:grid;grid-template-columns:1fr minmax(240px,32%);gap:4vw}canvas{width:100%;image-rendering:pixelated;background:#101519}
h1{font-size:clamp(25px,4vw,48px);letter-spacing:-.04em;margin:0 0 .4em}
small{font:600 14px monospace;color:#eabe79}button{padding:.5em .75em;background:#25323a;color:white;font:inherit;border:0;border-radius:4px;cursor:pointer}
button[aria-pressed=true]{background:#eabe79;color:#161517}label{display:block;margin-top:1em}input{accent-color:#eabe79}
p{color:#c6d1d6}i{display:inline-block;width:12px;height:12px;margin-right:8px}article{margin-top:20px}li{list-style:none}
@media(max-width:720px){main{display:block}}
</style>
<small>OFFICINA / 030</small><h1>Passaggi di servizio</h1>
<main><canvas width="640" height="640" aria-label="Pianta del piano selezionato"></canvas>
<section><nav><button>42</button> <button>43</button> <button>44</button></nav>
<p id="info" aria-live="polite"></p>
<label><input id="show" type="checkbox" checked> Mostra la 030</label>
<label><input id="secret" type="checkbox"> Svela il tesoro</label>
<article><li><i style="background:#51ddc1"></i>Passaggi e rientranze</li>
<li><i style="background:#f9dd87"></i>Ingresso</li>
<li><i style="background:#dc815c"></i>Varchi e uscita</li>
<li><i style="background:#9daec0"></i>Macchinari</li></article>
<p>Disattiva la 030 per confrontare la geometria con la 029. La pianta mostra il pavimento, compresi gli spazi occupati dagli arredi.</p>
</section></main>
<script>
const data=PLANS,ctx=document.querySelector('canvas').getContext('2d'),buttons=[...document.querySelectorAll('button')]
let level=0
function draw(){
 const m=data[level],next=document.querySelector('#show').checked
 buttons.forEach((b,i)=>b.setAttribute('aria-pressed',String(level===i)))
 ctx.clearRect(0,0,640,640)
 function tile(i,color,r=10){ctx.fillStyle=color;ctx.fillRect(i%64*10+5-r/2,Math.floor(i/64)*10+5-r/2,r,r)}
 m.floor.forEach(i=>tile(i,'#394956'))
 if(next){m.new.forEach(i=>tile(i,'#318e86'));m.routes.flat().forEach(i=>tile(i,'#51ddc1'))}
 m.doors.forEach(i=>tile(i,'#dc815c',12))
 m.machine.forEach(i=>tile(i,'#9daec0',14))
 tile(m.spawn,'#f9dd87',16)
 if(document.querySelector('#secret').checked)tile(m.goal,'#ff87dc',18)
 document.querySelector('#info').textContent='Piano '+(level+1)+' · '+(next?m.routes.length+' collegamenti, '+m.new.length+' celle aggiunte':'Configurazione 029')
}
buttons.forEach((b,i)=>b.onclick=()=>{level=i;draw()})
document.querySelectorAll('input').forEach(e=>e.onchange=draw)
draw()
</script></html>"""
(root/'analisi/030-planimetrie.html').write_text(page.replace('PLANS',json.dumps(plans)))
print([(p['seed'],len(p['new'])) for p in plans])
