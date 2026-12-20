"""Lossless visual comparison and playback of issued patrol orders from ECWolf."""
from pathlib import Path
from PIL import Image
import base64,io,json,re,zipfile,struct
root=Path(__file__).resolve().parents[1]
src=root/'.re/037'
dst=root/'analisi'
files=sorted((src/'visita').glob('1-*.ppm'))
first=files[0].stat().st_mtime
frames={int(p.stem[2:]):p for p in files if p.stat().st_mtime>=first}
pal=(root/'.re/run/lab/gamepal.dac').read_bytes()
colors=set(zip(*[iter(v*255//63 for v in pal)]*3))
def data(b):return base64.b64encode(b).decode()
views=[]
for t,name in [(10,'in-piedi'),(63,'accovacciato')]:
    im=Image.open(frames[min(frames,key=lambda k:abs(k-t))])
    assert not set(im.getdata())-colors
    out=dst/f'037-{name}.png'
    im.save(out)
    views.append(data(out.read_bytes()))
for p in frames.values():
    assert not set(Image.open(p).getdata())-colors,p
trace=(src/'azione.log').read_text()
assert all(x in trace for x in ('SIGHT037_OK','PATROL037_OK','sweep37','finish37'))
orders=[]
for t,x,y,u,v in re.findall(r'W26 (\d+) respond r\d+ (\d+),(\d+) -> r\d+ (\d+),(\d+)',trace):
    if int(y)==8 and int(v)==8 and 41<=int(x)<=49:
        orders.append([int(t),int(x),int(u)])
assert orders and orders[0][1:]==[42,41] and orders[-1][2]==50
assert all(a[2]==b[1] for a,b in zip(orders,orders[1:]))
finish=int(re.search(r'W26 (\d+) finish37',trace)[1])
orders.append([finish,50,50])
with zipfile.ZipFile(root/'mod/pk3/hush037-42-combat-it.pk3') as z:
    sounds=[data(z.read(f'sounds/HUSH37{i}.wav')) for i in range(3)]
    m=json.loads(z.read('spedizione.json'))[0]
    tag=m['map']
    room=z.read('room0371.bin')[8:]
    assert room[8*64+41] and room[8*64+50] and room[8*64+41]!=room[8*64+50]
    tiles=struct.unpack_from('<4096H',z.read('maps/'+tag+'.wad'),46)
cells=''
for y in range(5,12):
    for x in range(38,54):
        p=y*64+x
        fill=('#485659' if room[p] else '#383837') if 108<=tiles[p]<=111 else '#161c1d'
        cells+=f'<rect x="{(x-38)*30}" y="{(y-5)*30}" width="29" height="29" fill="{fill}"/>'
html="""<!doctype html><html lang="it"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Passi nelle ombre · Officina 037</title>
<style>
body{max-width:920px;margin:3vw auto;padding:0 4vw;background:#131819;color:#e5e6db;font:16px/1.5 system-ui}h1,h2{line-height:1.15}h1{font-size:clamp(28px,5vw,47px);margin:.3em 0}h2{font-size:23px;margin-top:1.6em}
small,output{color:#ffbe72;font:15px monospace}button{background:#2c3639;color:inherit;font:inherit;border:1px solid #576267;border-radius:4px;padding:.5em .9em;cursor:pointer}button[aria-pressed=true]{background:#ffbc74;color:#131819}
img,svg{width:100%;display:block;margin:14px 0;image-rendering:pixelated}input{width:100%;accent-color:#f5b87d}nav{display:flex;flex-wrap:wrap;gap:8px}article{display:grid;grid-template-columns:1.2fr 1fr;gap:22px;align-items:center}p{color:#c1cac7}strong{color:#a7e7e1}footer{margin:2em 0;font-size:14px;color:#a8b8b9}@media(max-width:680px){article{display:block}}
</style>
<small>OFFICINA 037 &nbsp; / &nbsp; SEME 42 &nbsp; / &nbsp; ECWOLF</small><h1>Passi nelle ombre</h1>
<p>Confronta le due altezze di visuale dallo stesso punto. In basso a sinistra trovi l'occhio, la postura e le monete disponibili.</p>
<nav><button id="up">In piedi</button><button id="low">Accovacciato</button></nav>
<img id="frame" alt="Vista dell’armeria nel motore di gioco">
<h2>Ascolta i suoni</h2>
<nav><button data-a="1">Passo</button><button data-a="0">Passo accovacciato</button><button data-a="2">Moneta</button></nav>
<p>La guardia può sentire la corsa entro 12 caselle, il passo entro 6, il passo accovacciato entro 2 e la moneta entro 18. Il suono segue le vie aperte.</p>
<h2>Dalla moneta alla stanza vicina</h2>
<article><svg viewBox="0 0 480 210" role="img" aria-label="Percorso della guardia attraverso il corridoio">CELLS
<circle cx="105" cy="105" r="10" fill="#ffbc74"/><path d="M105 105H375" stroke="#f8efbb" stroke-dasharray="3 5" stroke-width="2"/>
<path id="guard" d="M0 -11 L11 0 0 11 -11 0Z" fill="#a7e7e1" stroke="#121819" stroke-width="2"/></svg><div>
<output id="time"></output><p id="action"></p><input id="pos" type="range" min="0" value="0" aria-label="Ordine di pattuglia">
<button id="next">Ordine successivo</button><p>Il rombo indica la <strong>guardia</strong>. Il punto arancione è la moneta.</p></div></article>
<footer>Due fotogrammi originali di ECWolf nella palette VGA. La pianta ricostruisce gli ordini registrati durante una prova controllata con avvistamento disattivato. La vista è stata verificata separatamente.</footer>
<script>
const frames=VIEWS,sounds=SOUNDS,orders=ORDERS;
const get=id=>document.getElementById(id);
function view(i){get('frame').src='data:image/png;base64,'+frames[i];get('up').setAttribute('aria-pressed',String(!i));get('low').setAttribute('aria-pressed',String(!!i))}
get('up').onclick=()=>view(0);get('low').onclick=()=>view(1);view(0);
for(let b of document.querySelectorAll('[data-a]'))b.onclick=()=>new Audio('data:audio/wav;base64,'+sounds[b.dataset.a]).play();
const pos=get('pos');pos.max=orders.length-1;
function draw(){let i=+pos.value,[t,x,u]=orders[i];get('guard').setAttribute('transform','translate('+((x-38)*30+15)+' 105)');get('time').textContent=((t-orders[0][0])/70).toFixed(2)+' s · '+x+', 8';get('action').textContent=i===0?'La guardia sente la moneta e si avvicina.':i===1?'Raggiunta la fonte, decide di controllare la stanza vicina.':i===orders.length-1?'Ricerca conclusa. Riceve l’ordine di rientrare.':'La guardia avanza verso la casella '+u+', 8.'}
pos.oninput=draw;get('next').onclick=()=>{pos.value=(+pos.value+1)%orders.length;draw()};draw()
</script></html>"""
(dst/'037-banco.html').write_text(html.replace('CELLS',cells).replace('VIEWS',json.dumps(views)).replace('SOUNDS',json.dumps(sounds)).replace('ORDERS',json.dumps(orders)))
print('VGA037_OK',len(frames),'frames on DAC,',len(orders)-1,'walk orders')
