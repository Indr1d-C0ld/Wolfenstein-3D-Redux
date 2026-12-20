"""Lossless gallery of ECWolf framebuffer captures from the input probe."""
from pathlib import Path
from PIL import Image
import base64,io,json
root=Path(__file__).resolve().parents[1]
dst=root/'analisi'
def frames(folder):
    files=sorted((root/'.re/041'/folder).glob('1-*.ppm'))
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
print('VGA041_OK',len(f),'frames')
for t,name in [(312,'porta'),(791,'cassa'),(835,'quadro'),(883,'leva'),(941,'valvola'),(1115,'scorte'),(1150,'serratura')]:
    p=f[min(f,key=lambda k:abs(t-k))]
    Image.open(p).save(dst/f'041-{name}.png')
out=Image.new('RGB',(960,520))
for i,name in enumerate(('porta','cassa','leva','valvola')):
    im=Image.open(dst/f'041-{name}.png')
    out.paste(im.crop((240,154,720,414)),(480*(i%2),260*(i//2)))
out.save(dst/'041-dettaglio.png')
data=[]
for name,start,end,desc in [
 ('Porta di servizio',277,322,'Tieni E · La sinistra fa da appoggio. La destra vince la resistenza dopo 33 tic.'),
 ('Cassa',735,815,'Tieni E · Il primo tentativo si interrompe al rilascio. Il secondo solleva il coperchio e assegna il contenuto una sola volta.'),
 ('Quadro',820,854,'E · L’indice preme il comando. Il settore perde corrente dopo 7 tic.'),
 ('Leva',865,905,'E · La mano si chiude e tira verso il basso. Il meccanismo cambia stato dopo 13 tic.'),
 ('Valvola',910,1043,'Tieni E · Apertura in 30 tic. Per richiudere sotto pressione ne occorrono 40.'),
 ('Scorte',1049,1134,'E · Voltarsi prima della presa annulla il gesto. Il secondo tentativo raccoglie le scorte.'),
 ('Porta scorrevole',1135,1174,'E · Il banco tiene premuto il tasto sulla porta del segreto. Il motore riceve un singolo comando alla presa.')]:
    images=[[t,encode(p)] for t,p in f.items() if start<=t<=end]
    assert len(images)>=5
    data.append([name,desc,images])
html="""<!doctype html><html lang="it"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Officina 041 · Prese e resistenza</title>
<style>body{margin:4vw auto;max-width:980px;background:#141719;color:#e8e4de;font:16px/1.5 system-ui;padding:0 3vw}h1{font-size:clamp(23px,4vw,36px);margin:.35em 0}nav,section{display:flex;flex-wrap:wrap;gap:8px;align-items:center}small,output{font:15px monospace;color:#fac086}button,select{background:#30373a;color:inherit;font:inherit;border:1px solid #576267;border-radius:4px;padding:.4em .8em;cursor:pointer}button[aria-pressed=true]{background:#ffb877;color:#141719}img{display:block;width:100%;margin:16px 0;image-rendering:pixelated}input{flex:1;accent-color:#ffc087}footer{color:#afb6b5}</style>
<small>OFFICINA / 041 &nbsp; · &nbsp; ECWOLF &nbsp; / &nbsp; SEME 42</small><h1>Prese e resistenza</h1>
<nav id="tabs"></nav><img id="scene" alt="Vista in prima persona della prova"><section><button id="go">Riproduci</button><button id="back" aria-label="Precedente">◀</button><button id="next" aria-label="Successivo">▶</button><input id="pos" type="range" min="0" aria-label="Fotogramma"><output id="num"></output><select id="speed" aria-label="Velocità"><option value="1">1×</option><option value=".5" selected>½×</option><option value=".25">¼×</option></select></section>
<p id="info"></p><footer>Fotogrammi del motore. Le posizioni vengono impostate dal banco di prova. Un secondo di gioco equivale a 70 tic. La galleria è senza audio. Puoi usare le frecce per ispezionare ogni fase.</footer>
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
(dst/'041-banco.html').write_text(html.replace('DATA',json.dumps(data)))
print([(a,len(c)) for a,b,c in data])
