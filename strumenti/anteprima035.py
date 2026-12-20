"""Lossless gallery of ECWolf framebuffer captures from the input probe."""
from pathlib import Path
from PIL import Image
import base64,io,json
root=Path(__file__).resolve().parents[1]
dst=root/'analisi'
def frames(folder):
    files=sorted((root/'.re/035'/folder).glob('1-*.ppm'))
    start=files[0].stat().st_mtime
    return {int(p.stem[2:]):p for p in files if p.stat().st_mtime>=start}
def encode(p):
    buf=io.BytesIO()
    Image.open(p).save(buf,'PNG')
    return 'data:image/png;base64,'+base64.b64encode(buf.getvalue()).decode()
f=frames('visita')
c=frames('catena')
for t,name in [(5,'cassa'),(33,'aperta'),(78,'legno'),(92,'vetro'),(110,'schegge'),(155,'foro'),(195,'barile'),(243,'esplosione'),(282,'rottami'),(294,'armadio'),(393,'metallo')]:
    p=f[min(f,key=lambda k:abs(t-k))]
    Image.open(p).save(dst/f'035-{name}.png')
data=[]
for name,source,start,end,desc in [
 ('Cassa',f,1,81,'Apertura, ritiro del contenuto e rottura del legno.'),
 ('Vetrata',f,89,158,'Il primo colpo rompe la lastra. Il secondo raggiunge la parete in fondo.'),
 ('Barile',f,161,288,'Perdita, innesco, esplosione e rottami.'),
 ('Armadio',f,290,398,'Ammaccature e distacco delle lamiere.'),
 ('Catena',c,4,94,'Banco con due barili affiancati e una lastra di vetro.')]:
    images=[encode(p) for t,p in source.items() if start<=t<=end and t!=120]
    assert len(images)>9
    data.append([name,desc,images])
html="""<!doctype html><html lang="it"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Officina 035 · Vetri e rottami</title>
<style>body{margin:4vw auto;max-width:980px;background:#141719;color:#e8e4de;font:16px/1.5 system-ui;padding:0 3vw}h1{font-size:clamp(23px,4vw,36px);margin:.35em 0}nav,section{display:flex;flex-wrap:wrap;gap:8px;align-items:center}small,output{font:15px monospace;color:#fac086}button,select{background:#30373a;color:inherit;font:inherit;border:1px solid #576267;border-radius:4px;padding:.4em .8em;cursor:pointer}button[aria-pressed=true]{background:#ffb877;color:#141719}img{display:block;width:100%;margin:16px 0;image-rendering:pixelated}input{flex:1;accent-color:#ffc087}footer{color:#afb6b5}</style>
<small>OFFICINA / 035 &nbsp; · &nbsp; ECWOLF &nbsp; / &nbsp; SEME 42</small><h1>Vetri e rottami</h1>
<nav id="tabs"></nav><img id="scene" alt="Vista in prima persona della prova"><section><button id="go">Riproduci</button><button id="back" aria-label="Precedente">◀</button><button id="next" aria-label="Successivo">▶</button><input id="pos" type="range" min="0" aria-label="Fotogramma"><output id="num"></output><select id="speed" aria-label="Velocità"><option value="1">1×</option><option value=".5" selected>½×</option><option value=".25">¼×</option></select></section>
<p id="info"></p><footer>Fotogrammi del motore. Le sequenze contengono lampi di spari ed esplosioni. Puoi usare le frecce per ispezionare ogni fase.</footer>
<script>
const data=DATA;
let clip,i=0,timer;
function draw(){scene.src=clip[i];pos.value=i;num.value=(i+1)+' / '+clip.length}
function pause(){clearInterval(timer);timer=null;go.textContent='Riproduci'}
function step(d){pause();i=(i+d+clip.length)%clip.length;draw()}
function play(){pause();if(i===clip.length-1)i=0;draw();go.textContent='Pausa';timer=setInterval(()=>{if(i===clip.length-1)pause();else{i++;draw()}},4000/70/speed.value)}
data.forEach(([name,desc,frames],n)=>{let b=document.createElement('button');b.textContent=name;tabs.append(b);
b.onclick=()=>{pause();i=0;clip=frames;pos.max=clip.length-1;info.textContent=desc;for(let t of tabs.children)t.setAttribute('aria-pressed',String(t===b));draw()}});
back.onclick=()=>step(-1);next.onclick=()=>step(1);go.onclick=()=>timer?pause():play();
pos.oninput=()=>{pause();i=+pos.value;draw()};speed.onchange=()=>{if(timer)play()};
document.onkeydown=e=>{if(e.target===speed||e.target===pos)return;if(e.key==='ArrowRight')step(1);if(e.key==='ArrowLeft')step(-1)};tabs.firstChild.click()
</script></html>"""
(dst/'035-banco.html').write_text(html.replace('DATA',json.dumps(data)))
print([(a,len(c)) for a,b,c in data])
