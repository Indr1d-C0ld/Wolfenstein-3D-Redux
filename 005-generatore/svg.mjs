// SVG autonomo. Le polilinee mantengono anche i passi ripetuti.
export function svg(m,proof) {
  const mint='#62f9bf',gold='#ffd164',pink='#fc93db',blue='#89bcff',red='#ff7868'
  const floor='#324459',wall='#101c2a',ink='#0b1621',paper='#eff4ff'
  const labels={I:'Ingresso',K:'Chiave',D:'Porta a chiave',O:'Obiettivo',U:'Uscita',S:'Passaggio segreto',
    reward:'Premio',ammo:'Munizioni',health:'Cure',enemy:'Nemico',X:'Copertura solida',decor:'Decorazione',light:'Luce'}
  const colors={I:mint,K:gold,D:gold,O:mint,U:mint,S:pink,reward:pink,ammo:blue,health:mint,enemy:red,X:'#98a9bc',decor:'#8091a6',light:gold}
  const out=[`<svg xmlns="http://www.w3.org/2000/svg" width="1440" height="1120" viewBox="0 0 1440 1120">
  <title>Orchestra · Piano ${m.seed} · Percorso verificato</title>
  <defs><pattern id="grid" width="16" height="16" patternUnits="userSpaceOnUse"><path d="M16 0H0V16" stroke="#667b90" opacity=".23" fill="none"/></pattern></defs>
  <rect width="1440" height="1120" fill="${ink}"/>
  <g font-family="DejaVu Sans,sans-serif" fill="${paper}">`]
  const add=s=>out.push(s)
  function text(x,y,value,size=17,color=paper,bold=false) {
    add(`<text x="${x}" y="${y}" font-size="${size}" fill="${color}" font-weight="${bold?'bold':'normal'}">${value}</text>`)
  }
  function mark(x,y,k) {
    const c=colors[k]
    const glyph={
      enemy:'M0 -7L7 6H-7Z',health:'M-2 -6H2V-2H6V2H2V6H-2V2H-6V-2H-2Z',
      ammo:'M-6 -5H-1V5H-6ZM1 -5H6V5H1Z',reward:'M0 -9L9 0L0 9L-9 0Z',
      X:'M-8 -8H8V8H-8Z',decor:'M-3 -3H3V3H-3Z',light:'M0 -5L2 -1L5 0L2 1L0 5L-2 1L-5 0L-2 -1Z'
    }[k]
    add(`<g transform="translate(${x} ${y})">`)
    if(glyph) add(`<path d="${glyph}" fill="${c}" stroke="${ink}" stroke-width="1.5"/>`)
    else {
      add(`<rect x="-8" y="-8" width="16" height="16" rx="3" fill="${c}" stroke="${ink}"/>`)
      text(-5,5,k,13,ink,true)
    }
    add('</g>')
  }
  for(let n=0;n<64;n+=8) {
    text(51+n*16,36,n,13,'#92a7bd')
    text(18,61+n*16,n,13,'#92a7bd')
  }
  add(`<g transform="translate(48 48)"><rect width="1024" height="1024" fill="${wall}" stroke="#42576b"/>`)
  m.tiles.forEach((row,y)=>{
    for(const run of row.matchAll(/[^#]+/g))
      add(`<rect x="${run.index*16}" y="${y*16}" width="${run[0].length*16}" height="16" fill="${floor}"/>`)
  })
  add('<rect width="1024" height="1024" fill="url(#grid)"/>')
  function line(path,color,dash,width) {
    const points=path.map(({x,y})=>(16*x+8)+','+(16*y+8)).join(' ')
    add(`<polyline points="${points}" stroke="${color}" stroke-width="${width}" stroke-dasharray="${dash}" stroke-linejoin="round" fill="none"/>`)
  }
  line(proof.alternative.second,blue,'9 5',4)
  line(proof.path,mint,'none',5)
  line(proof.excursion,pink,'3 6',3)
  m.tiles.forEach((row,y)=>[...row].forEach((t,x)=>{if('DSX'.includes(t)) mark(16*x+8,16*y+8,t)}))
  for(const p of m.entities) mark(16*p.x+8,16*p.y+8,p.type)
  for(const [k,p] of Object.entries({I:m.spawn,K:m.key,O:m.objective,U:m.exit})) mark(16*p.x+8,16*p.y+8,k)
  add('</g>')
  const x=1110
  text(x,68,'ORCHESTRA   /   005',17,mint,true)
  text(x,123,'Piano '+m.seed,31,paper,true)
  text(x,160,'64 × 64     ·     Nord ↑     ·     v1',17,'#abc0d6')
  text(x,223,'PERCORSI',15,'#abc0d6',true)
  ;['Certificato','Alternativa fino a K','Deviazione al premio'].forEach((s,i)=>{
    const y=262+i*36,c=[mint,blue,pink][i]
    add(`<path d="M${x} ${y-6}h42" stroke="${c}" stroke-width="4" stroke-dasharray="${['none','9 5','3 6'][i]}"/>`)
    text(x+56,y,s)
  })
  text(x,395,'LEGENDA',15,'#abc0d6',true)
  Object.entries(labels).forEach(([k,s],i)=>{
    const y=433+34*i
    mark(x+9,y-6,k)
    text(x+33,y,k==='reward'?s+' · '+m.config.costAmmo+' colpi':s)
  })
  text(x,914,'PASSI   /   COLPI RESIDUI',15,'#abc0d6',true)
  for(const [i,p] of [proof.save,proof.buy].entries()) {
    text(x,956+i*40,i?'Acquista':'Conserva',18,i?pink:mint,true)
    text(x+140,956+i*40,p.steps+'   /   '+p.remaining,18)
  }
  text(x,1062,'I  →  K  →  D  →  O  →  U',19,paper,true)
  return out.join('\n')+'\n</g></svg>\n'
}
