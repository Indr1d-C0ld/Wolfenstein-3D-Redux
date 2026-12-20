"""Offline optional guide to a generated floor, including spoilers."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'mod'))
from quartieri025 import *
seed=int(sys.argv[1]) if len(sys.argv)>1 else 42
out,m,a,d,stations=generate(seed,True,'it')
with zipfile.ZipFile(out) as z:rooms=json.loads(z.read('melchior.json'))['rooms']
colors=['#aa663a','#bd553b','#388a9c','#9377a9','#827e6c','#865449','#877159','#776254','#49857e','#967949','#864237','#536b7d']
labels=['Armeria','Caldaia','Cisterna','Tesoreria','Uscita','Posto di blocco','Caserma','Deposito','Infermeria','Mensa','Officina','Corpo di guardia']
svg=['''<svg xmlns="http://www.w3.org/2000/svg" width="1080" height="780" viewBox="0 0 1080 780">
<rect width="1080" height="780" fill="#101921"/><g font-family="DejaVu Sans,sans-serif" fill="#f3e7d4">
<text x="36" y="52" font-weight="bold" font-size="29">Officina    /    Quartieri procedurali</text>
<text x="742" y="52" font-size="21" fill="#f0bd73">SEME  %s</text>
<g transform="translate(36 90)">'''%seed]
paint={}
for r,item in zip(m['rooms'],rooms):
    idx=list(styles).index(item['theme'])
    for x in range(r['x'],r['x']+r['w']):
        for y in range(r['y'],r['y']+r['h']):paint[x+64*y]=colors[idx]
for p,t in enumerate(a):
    if t not in (90,91,92,93,94,95,54,108,109,110,111):continue
    fill=paint.get(p,'#bdc9ca')
    svg.append(f'<rect x="{p%64*10}" y="{p//64*10}" width="10" height="10" fill="{fill}"/>')
for i,c in enumerate(colors):
    svg.append(f'<rect x="705" y="{i*26}" width="16" height="16" fill="{c}"/><text x="737" y="{i*26+14}" font-size="17">{labels[i]}</text>')
marks=[(pos(m['spawn']),'Partenza'),(stations[802][1],'Banco munizioni'),(stations[800][1],'Accendi la caldaia'),(pos(m['key']),'Chiave d’oro'),(d['gold'],'Porta dorata'),(stations[801][1],'Pozzo e chiave d’argento'),(d['silver'],'Porta argentata'),(d['exit'],'Attiva il terminale'),(d['secret'],'Passaggio segreto')]
def mark(i,x,y):
    svg.append(f'<circle cx="{x}" cy="{y}" r="11" fill="#17232f" stroke="#ffce80" stroke-width="2"/><text x="{x}" y="{y+5}" font-size="14" font-weight="bold" text-anchor="middle">{i}</text>')
for i,(p,title) in enumerate(marks,1):
    y=332+32*i
    mark(i,5+p%64*10,5+p//64*10)
    mark(i,714,y)
    svg.append(f'<text x="737" y="{y+6}" font-size="17">{title}</text>')
svg.append('</g></g></svg>')
(ROOT/f'analisi/025-pianta-{seed}.svg').write_text('\n'.join(svg))
