"""Generate an offline sound and material reference from the test captures."""
from pathlib import Path
import base64,io,json,zipfile
from PIL import Image
root=Path(__file__).resolve().parents[1]
def uri(data,kind='image/png'):
    return 'data:'+kind+';base64,'+base64.b64encode(data).decode()
frames=sorted((root/'.re/031/stati').glob('1-*.ppm'))
shots=[]
for target,name in [(6,'emergenza'),(41,'corrente'),(81,'allarme')]:
    path=min(frames,key=lambda p:abs(int(p.stem[2:])-target))
    im=Image.open(path)
    buf=io.BytesIO();im.save(buf,'PNG')
    (root/f'analisi/031-{name}.png').write_bytes(buf.getvalue())
    shots.append(uri(buf.getvalue()))
html="""<!doctype html><html lang="it"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Officina 031 · Fabbrica abbandonata</title>
<style>
*{box-sizing:border-box}body{max-width:980px;margin:auto;background:#111719;color:#f5eee2;font:16px/1.5 system-ui;padding:24px}
h1{font-size:clamp(28px,5vw,46px);margin:0 0 .45em;letter-spacing:-.04em}small{font:600 14px monospace;color:#eabe79}
button{color:white;background:#2c393b;cursor:pointer;padding:9px 14px;border:0;border-radius:4px;font:inherit}
button[aria-pressed=true]{color:#111719;background:#eabe79}nav{display:flex;flex-wrap:wrap;gap:8px}
img{image-rendering:pixelated;display:block;margin-top:14px;width:100%}#view{aspect-ratio:912/454}
section{display:grid;grid-template-columns:repeat(auto-fit,minmax(170px,1fr));gap:12px}
article{background:#1b2529;padding:12px;border-radius:6px}article img{aspect-ratio:1;background:#384046}
h3{margin:0}audio{width:100%;height:34px;margin-top:12px}p{color:#c6d1d6}footer{margin-top:22px}
</style>
<small>OFFICINA / 031</small><h1>Fabbrica abbandonata</h1>
<nav><button>Ingresso</button><button>Caldaia attiva</button><button>Allarme e pompa</button></nav>
<img id="view" alt="Vista in ECWolf del primo piano"><p id="description" aria-live="polite"></p>
<h2>Dettagli e suoni</h2><section>CARDS</section>
<footer><button id="pause">Ferma le animazioni</button><p>Catture della prova a posa fissa nel motore. Gli stati sono stati impostati nella build di collaudo. I campioni mono qui sono isolati. Nel gioco distanza e posizione modificano il loro volume e la distribuzione stereo.</p></footer>
<script>
const shots=SHOTS,frames=FRAMES
const notes=['Luce rossa, perdita dal soffitto e scintille dai cavi scoperti.','La corrente stabilizza le lampade. Le scariche cessano e lo sfiato accelera.','La pompa arresta le gocce. Durante l’allarme tornano la luce rossa e le scariche.']
const states=[...document.querySelectorAll('nav button')]
function select(i){
 document.querySelector('#view').src=shots[i]
 document.querySelector('#description').textContent=notes[i]
 states.forEach((b,j)=>b.setAttribute('aria-pressed',String(i===j)))
}
states.forEach((b,j)=>b.onclick=()=>select(j))
select(0)
let running=!matchMedia('(prefers-reduced-motion: reduce)').matches,t=0
const pause=document.querySelector('#pause')
const label=()=>pause.textContent=running?'Ferma le animazioni':'Avvia le animazioni'
pause.onclick=()=>{running=!running;label()}
label()
const sprites=[...document.querySelectorAll('article img')]
function draw(){sprites.forEach((el,k)=>el.src=frames[k][t%frames[k].length])}
draw()
setInterval(()=>{if(running&&!document.hidden){t++;draw()}},1000*4/70)
</script></html>"""
cards='';art=[]
with zipfile.ZipFile(root/'mod/pk3/fabbric031.pk3') as z:
    for i,(name,page,n) in enumerate([('Sfiato',174,32),('Scariche',175,32),('Perdita',176,16),('Ventilatore',171,16)]):
        art.append([uri(z.read(f'textures/R{page}00{j:02d}.png')) for j in range(n)])
        sound=uri(z.read(f'sounds/ENV31{i}.wav'),'audio/wav')
        cards+=f'<article><h3>{name}</h3><img alt="{name}"><audio controls preload="none" aria-label="{name}" src="{sound}"></audio></article>'
(root/'analisi/031-fabbrica.html').write_text(html.replace('CARDS',cards).replace('SHOTS',json.dumps(shots)).replace('FRAMES',json.dumps(art)))
