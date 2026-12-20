"""Offline optional guide. Render only geometry and breach points from the playable package."""
from pathlib import Path
import json,struct,zipfile
root=Path(__file__).resolve().parents[1]
html="""<!doctype html><html lang="it"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Officina 036 · Pianta dei varchi</title>
<style>body{max-width:740px;background:#141719;color:#ece3d4;margin:3vw auto;padding:0 4vw;font:16px/1.5 system-ui}h1{font-size:26px}summary{cursor:pointer;padding:12px 0;color:#ffcb83}details{border-top:1px solid #52575a}svg{width:100%;max-height:70vh}label{cursor:pointer}input:not(:checked)~details .route{display:none}b{color:#ffcb83}</style>
<h1>Officina 036 · Spedizione 42</h1>
<p>Parti dal <span style="color:#80ffa2">triangolo verde</span>. Le frecce indicano la direzione iniziale. Cerca i <b>rombi arancio</b> per le pareti e i <span style="color:#75dfff">quadrati azzurri</span> per le porte di servizio. Gli arredi e le pattuglie sono omessi.</p>
<input type="checkbox" id="show" checked><label for="show"> Mostra varchi e scorciatoie</label>"""
with zipfile.ZipFile(root/'mod/pk3/cut036-42-combat-it.pk3') as z:
    for m in json.loads(z.read('spedizione.json')):
        tiles=struct.unpack_from('<8192H',z.read('maps/'+m['map']+'.wad'),46)
        html+=f"""<details {'open' if m['floor']==1 else ''}><summary>Piano {m['floor']} · Seme {m['seed']}</summary><svg viewBox="0 0 640 640" role="img" aria-label="Planimetria del piano {m['floor']}"><rect width="640" height="640" fill="#22292d"/>"""
        def xy(p):return (p%64*10+5,p//64*10+5)
        for t,color in [(range(108,112),'#626c71'),(range(90,96),'#aaa18c')]:
            path=''.join(f'M{x-5} {y-5}h10v10h-10z' for p,v in enumerate(tiles[:4096]) if v in t for x,y in [xy(p)])
            html+=f'<path fill="{color}" d="{path}"/>'
        for r in m['breaches']:
            pts=' '.join('%d,%d'%xy(p) for p in r[1:-1])
            x,y=xy(r[1]);u,v=xy(r[-2])
            html+=f'<g class="route"><polyline points="{pts}" stroke="#f8efbb" stroke-width="4" fill="none"/><path d="M{x} {y-9}l9 9 -9 9 -9 -9z" fill="#ffb041" stroke="#181819"/><rect x="{u-7}" y="{v-7}" width="14" height="14" fill="#75dfff" stroke="#181819"/></g>'
        spawn,=[p for p,v in enumerate(tiles[4096:]) if 19<=v<=22]
        x,y=xy(spawn)
        html+=f'<path transform="translate({x} {y}) rotate({(tiles[4096+spawn]-19)*90})" d="M0 -12L9 9 0 5 -9 9Z" fill="#80ffa2" stroke="#141719"/></svg></details>'
(root/'analisi/036-mappe.html').write_text(html+'</html>')
