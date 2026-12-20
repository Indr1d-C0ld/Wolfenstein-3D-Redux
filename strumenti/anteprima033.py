from pathlib import Path
from PIL import Image
import io,base64,json
root=Path(__file__).resolve().parents[1]
dst=root/'analisi'
def uri(raw):return 'data:image/png;base64,'+base64.b64encode(raw).decode()
def read(mode,start,end):
    files=sorted((root/'.re/033'/mode).glob('1-*.ppm'))
    latest=max(f.stat().st_mtime for f in files)
    data=[]
    for f in files:
        tick=int(f.stem[2:])
        if latest-f.stat().st_mtime>35 or not start<=tick<=end:continue
        buf=io.BytesIO()
        Image.open(f).save(buf,'PNG')
        data.append(uri(buf.getvalue()))
    assert len(data)>20
    return data
for t,label in [(61,'vapore'),(193,'fuoco'),(245,'fumo'),(41,'quadro')]:
    Image.open(root/f'.re/033/visita/1-{t:05d}.ppm').save(dst/f'033-{label}.png')
data=[read('mist',5,128),read('visita',145,297),[uri((dst/'032-vapore.png').read_bytes())]]
html="""<!doctype html><html lang="it"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Officina 033 · Banco VGA</title>
<style>body{max-width:980px;margin:4vw auto;padding:0 3vw;background:#131618;color:#ebe6da;font:16px/1.5 system-ui}h1{font-size:clamp(22px,4vw,36px);margin:.3em 0}small,output{color:#ffa25d;font:15px monospace}img{width:100%;image-rendering:pixelated;display:block;margin:16px 0}button,select{background:#293035;color:inherit;font:inherit;border:1px solid #596167;padding:.4em .8em;border-radius:4px;cursor:pointer}button[aria-pressed=true]{background:#ffad6e;color:#171514}section,nav{display:flex;gap:8px;align-items:center;flex-wrap:wrap}input{flex:1;accent-color:#ffa25d}p{color:#c3c6c7}</style>
<small>OFFICINA / 033 &nbsp; · &nbsp; ECWOLF &nbsp; / &nbsp; SEME 42</small>
<h1>Vapore, incendio e blackout</h1>
<nav><button>Vapore 033</button><button>Incendio e fumo</button><button>Vapore 032 · foto</button></nav>
<img id="shot" alt="Vista dal gioco della postazione e della griglia">
<section><button id="toggle">Riproduci</button><button id="prev" aria-label="Indietro">◀</button><button id="next" aria-label="Avanti">▶</button><input id="pos" aria-label="Fotogramma" type="range" min="0"><output id="count"></output><select id="speed" aria-label="Velocità"><option value="1">1×</option><option value=".5">½×</option><option value=".25">¼×</option></select></section>
<p>Fotogrammi dal motore a posa fissa. Il ciclo dell’incendio contiene lampi. Premi Riproduci per avviarlo o usa le frecce per ispezionare i singoli fotogrammi.</p>
<script>
const frames=DATA, tabs=Array.from(document.querySelectorAll('nav button'));
let k=0,i=0,timer;
function draw(){shot.src=frames[k][i];pos.value=i;count.value=(i+1)+' / '+frames[k].length}
function stop(){clearInterval(timer);timer=null;toggle.textContent='Riproduci'}
function step(d){i=(i+d+frames[k].length)%frames[k].length;draw()}
function play(){stop();timer=setInterval(()=>step(1),4000/70/speed.value);toggle.textContent='Pausa'}
function pick(n){stop();k=n;i=0;pos.max=frames[k].length-1;tabs.forEach((b,j)=>b.setAttribute('aria-pressed',j===n));for(let b of [toggle,prev,next,pos,speed])b.disabled=n===2;draw()}
tabs.forEach((b,n)=>b.onclick=()=>pick(n));prev.onclick=()=>{stop();step(-1)};next.onclick=()=>{stop();step(1)};
pos.oninput=()=>{stop();i=+pos.value;draw()};toggle.onclick=()=>timer?stop():play();speed.onchange=()=>{if(timer)play()};
document.onkeydown=e=>{if(e.target===pos||e.target===speed)return;if(e.key==='ArrowRight')next.click();if(e.key==='ArrowLeft')prev.click()};pick(0)
</script></html>"""
(dst/'033-banco.html').write_text(html.replace('DATA',json.dumps(data)))
print(list(map(len,data)))
