"""Lossless gallery of ECWolf framebuffer captures from the input probe."""
from pathlib import Path
from PIL import Image
import base64,io,json
root=Path(__file__).resolve().parents[1]
dst=root/'analisi'
def frames(folder):
    files=sorted((root/'.re/040'/folder).glob('1-*.ppm'))
    start=files[0].stat().st_mtime
    return {int(p.stem[2:]):p for p in files if p.stat().st_mtime>=start}
def encode(p):
    buf=io.BytesIO()
    Image.open(p).save(buf,'PNG')
    return 'data:image/png;base64,'+base64.b64encode(buf.getvalue()).decode()
f=frames('azione')
pal=(root/'.re/run/lab/gamepal.dac').read_bytes()
colors=set(zip(*[iter(v*255//63 for v in pal)]*3))
for t,p in f.items():
    img=Image.open(p)
    assert img.getcolors(256) and all(rgb in colors for _,rgb in img.getcolors(256)),t
print('VGA040_OK',len(f),'frames')
for t,name in [(448,'luce'),(483,'blackout'),(649,'ricarica'),(585,'sparo'),(25,'presa'),(154,'trasporto'),(198,'armadietto'),(242,'moneta'),(291,'porta'),(341,'coltello')]:
    p=f[min(f,key=lambda k:abs(t-k))]
    Image.open(p).save(dst/f'040-{name}.png')
data=[]
for name,start,end,desc in [
 ('Ricarica',605,705,'R · La mano sinistra accompagna il caricatore e lo innesta. La pistola torna in posizione.'),
 ('Blackout',432,503,'Posa fissa di controllo. Il banco spegne il circuito della stanza al tic 467.'),
 ('Rinculo',545,610,'Pistola · Il lampo rischiara la presa e il polso recupera la posizione.'),
 ('Armadietto',175,227,'L · Le ante si aprono sul mobile. Le mani rilasciano il tessuto e rientrano mentre le ante si richiudono.'),
 ('Moneta',228,275,'Q · Presa fra le dita, rilascio e rotazione. Il richiamo sonoro scatta dopo 28 tic.'),
 ('Porta',276,320,'E · La porta di servizio diventa attraversabile quando la mano raggiunge la maniglia.'),
 ('Coltello',321,366,'1 · Estrazione del coltello con la posa originale della rimasterizzazione 040.'),
 ('Trasporto',51,174,'X · Presa del tessuto, rilascio e seconda presa. Durante il cammino il peso si sposta fra le mani.'),
 ('Interruzione',365,425,'Q e attacco · Il primo lancio è bloccato dal muro. Dopo il cambio di posizione il secondo riesce e il coltello interrompe il gesto.'),
 ('Azione furtiva',5,50,'C + Z · La presa frontale viene respinta. Il banco orienta il soldato di spalle per la seconda prova.')]:
    images=[[t,encode(p)] for t,p in f.items() if start<=t<=end]
    assert len(images)>=5
    data.append([name,desc,images])
html="""<!doctype html><html lang="it"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Officina 040 · Luce e impugnature</title>
<style>body{margin:4vw auto;max-width:980px;background:#141719;color:#e8e4de;font:16px/1.5 system-ui;padding:0 3vw}h1{font-size:clamp(23px,4vw,36px);margin:.35em 0}nav,section{display:flex;flex-wrap:wrap;gap:8px;align-items:center}small,output{font:15px monospace;color:#fac086}button,select{background:#30373a;color:inherit;font:inherit;border:1px solid #576267;border-radius:4px;padding:.4em .8em;cursor:pointer}button[aria-pressed=true]{background:#ffb877;color:#141719}img{display:block;width:100%;margin:16px 0;image-rendering:pixelated}input{flex:1;accent-color:#ffc087}footer{color:#afb6b5}</style>
<small>OFFICINA / 040 &nbsp; · &nbsp; ECWOLF &nbsp; / &nbsp; SEME 42</small><h1>Luce e impugnature</h1>
<nav id="tabs"></nav><img id="scene" alt="Vista in prima persona della prova"><section><button id="go">Riproduci</button><button id="back" aria-label="Precedente">◀</button><button id="next" aria-label="Successivo">▶</button><input id="pos" type="range" min="0" aria-label="Fotogramma"><output id="num"></output><select id="speed" aria-label="Velocità"><option value="1">1×</option><option value=".5" selected>½×</option><option value=".25">¼×</option></select></section>
<p id="info"></p><footer>Fotogrammi del motore. Le posizioni vengono impostate dal banco di prova. La sequenza furtiva mostra combattimento. La galleria è senza audio. Puoi usare le frecce per ispezionare ogni fase.</footer>
<script>
const data=DATA;
let clip,i=0,timer;
function draw(){scene.src=clip[i][1];pos.value=i;num.value=(i+1)+' / '+clip.length+' · '+((clip[i][0]-clip[0][0])/70).toFixed(2)+' s'}
function pause(){clearTimeout(timer);timer=null;go.textContent='Riproduci'}
function step(d){pause();i=(i+d+clip.length)%clip.length;draw()}
function schedule(){
 if(i>=clip.length-1){pause();return}
 timer=setTimeout(()=>{i++;draw();schedule()},1000*(clip[i+1][0]-clip[i][0])/70/Number(speed.value))
}
function play(){pause();if(i===clip.length-1)i=0;draw();go.textContent='Pausa';schedule()}
data.forEach(([name,desc,frames],n)=>{let b=document.createElement('button');b.textContent=name;tabs.append(b);
b.onclick=()=>{pause();i=0;clip=frames;pos.max=clip.length-1;info.textContent=desc;for(let t of tabs.children)t.setAttribute('aria-pressed',String(t===b));draw()}});
back.onclick=()=>step(-1);next.onclick=()=>step(1);go.onclick=()=>timer?pause():play();
pos.oninput=()=>{pause();i=+pos.value;draw()};speed.onchange=()=>{if(timer)play()};
document.onkeydown=e=>{if(e.target===speed||e.target===pos)return;if(e.key==='ArrowRight')step(1);if(e.key==='ArrowLeft')step(-1)};tabs.firstChild.click()
</script></html>"""
(dst/'040-banco.html').write_text(html.replace('DATA',json.dumps(data)))
print([(a,len(c)) for a,b,c in data])
