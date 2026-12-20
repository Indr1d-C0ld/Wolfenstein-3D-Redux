import {readFileSync} from 'node:fs'
import {main,check,config,range} from './formato.mjs'

const N=4096, steps=[1,64,-1,-64]
const id=p=>64*p.y+p.x
const point=i=>({x:i%64,y:i>>6})
const integer=(n,label)=>range(n,1,Number.MAX_SAFE_INTEGER,label)

function inspect(m) {
  check(m.schema==='wolf.piano.v1' && typeof m.generator==='string' && m.generator.length,'intestazione')
  range(m.seed,0,4294967295,'seed')
  range(m.attempt,1,16,'attempt')
  config(m.config)
  check(Array.isArray(m.tiles) && m.tiles.length===64 && m.tiles.every(row=>
    typeof row==='string' && row.length===64 && /^[#.DSX]+$/.test(row)),'tiles')
  const grid=m.tiles.join('')
  for(let i=0;i<64;i++) check([i,4032+i,64*i,64*i+63].every(p=>grid[p]==='#'),'bordo aperto')
  for(const t of ['D','S']) check(grid.indexOf(t)>=0 && grid.indexOf(t)===grid.lastIndexOf(t),t+' non unica')
  const occupied=new Set()
  function place(p) {
    range(p.x,1,62,'x')
    range(p.y,1,62,'y')
    check(grid[id(p)]==='.', 'punto fuori pavimento')
    check(!occupied.has(id(p)), 'sovrapposizione')
    occupied.add(id(p))
  }
  for(const p of [m.spawn,m.key,m.objective,m.exit]) place(p)
  check(['N','E','S','W'].includes(m.spawn.dir),'direzione')
  const names=new Set(),roles=new Set(),areas=new Set()
  check(Array.isArray(m.rooms),'rooms')
  for(const {id:name,role,x,y,w,h} of m.rooms) {
    check(typeof name==='string' && name.length && !names.has(name),'id stanza')
    names.add(name)
    check(typeof role==='string' && role.length,'ruolo')
    roles.add(role)
    range(x,1,62,'x stanza'); range(y,1,62,'y stanza')
    range(w,1,63-x,'larghezza'); range(h,1,63-y,'altezza')
    for(let a=x;a<x+w;a++) for(let b=y;b<y+h;b++) {
      check(!areas.has(a+64*b),'stanze sovrapposte')
      areas.add(a+64*b)
    }
  }
  for(const role of ['start','storage','guard','objective','exit','secret']) check(roles.has(role),'manca '+role)
  check(Array.isArray(m.entities),'entities')
  const items=new Map()
  for(const item of m.entities) {
    place(item)
    const {type,amount,costAmmo}=item
    check(['ammo','health','enemy','reward','light','decor'].includes(type),'tipo entità')
    if(['ammo','health'].includes(type) || 'amount' in item) integer(amount,'amount')
    if(type==='reward' || 'costAmmo' in item) integer(costAmmo,'costAmmo')
    if(type==='reward') check(costAmmo===m.config.costAmmo,'costo incoerente')
    items.set(id(item),item)
  }
  for(const type of ['ammo','health','enemy','reward']) check(m.entities.some(i=>i.type===type),'manca '+type)
  check(m.entities.filter(i=>i.type==='reward').length===1,'premio non unico')
  return {grid,items}
}

// Ricerca senza stato per i tagli, con quattro strati per la missione.
// Un bordo verificato prima della BFS impedisce il riavvolgimento tra righe.
function search(grid,from,{stop=-1,cut=-1,lock=false,hide=false,mission}={}) {
  const size=mission?4*N:N
  const queue=new Int16Array(size),prev=new Int16Array(size).fill(-1)
  let head=0,tail=1
  queue[0]=prev[from]=from
  while(head<tail) {
    const u=queue[head++],pos=u%N
    if(pos===stop && (!mission || u>=3*N)) {
      const path=[]
      for(let v=u;;v=prev[v]) {
        path.push(v%N)
        if(v===from) return path.reverse()
      }
    }
    for(const delta of steps) {
      const p=pos+delta,t=grid[p]
      if(t==='#'||t==='X'||p===cut||(hide && t==='S')||(lock && t==='D')) continue
      let v=p
      if(mission) {
        let flags=u>>12
        if(t==='D' && !(flags&1)) continue
        if(p===mission.key) flags|=1
        if(p===mission.objective) flags|=2
        if(p===mission.exit && flags!==3) continue
        v+=flags*N
      }
      if(prev[v]!==-1) continue
      prev[v]=u
      queue[tail++]=v
    }
  }
  return stop===-1?prev:null
}

function alternative(grid,start,key) {
  const opts={lock:true,hide:true,stop:key}
  const first=search(grid,start,opts)
  check(first,'chiave irraggiungibile senza segreto a porta chiusa')
  // Tre sezioni consecutive con pareti laterali, per escludere deviazioni in sala.
  for(const p of first) for(const [along,across] of [[1,64],[64,1]]) {
    if(![-1,0,1].every(k=>{
      const q=p+k*along
      return grid[q]==='.' && grid[q+across]==='#' && grid[q-across]==='#'
    }) || p===start || p===key) continue
    const second=search(grid,start,{...opts,cut:p})
    if(second) return {cut:point(p),first:first.map(point),second:second.map(point)}
  }
  throw Error('nessun ramo alternativo verso la chiave')
}

function simulate(path,items,buy) {
  let ammo=0,health=0,kills=0,paid=0,collected=0
  const seen=new Set()
  for(const p of path) {
    const item=items.get(p)
    if(!item || seen.has(p)) continue
    seen.add(p)
    switch(item.type) {
      case 'ammo': ammo+=item.amount; collected+=item.amount; break
      case 'health': health+=item.amount; break
      case 'enemy': ammo--; kills++; break
      case 'reward': if(buy) { paid=item.costAmmo; ammo-=paid } break
    }
    check([health,ammo,collected].every(Number.isSafeInteger),'somma fuori intervallo')
    check(ammo>=0,'munizioni insufficienti')
  }
  check(!buy || paid>0,'premio non acquistato')
  return {collected,kills,health,paid,remaining:ammo,steps:path.length-1}
}

export function validate(m) {
  const {grid,items}=inspect(m)
  const [start,key,objective,exit]=[m.spawn,m.key,m.objective,m.exit].map(id)
  const door=grid.indexOf('D'),secret=grid.indexOf('S')
  const reward=id(m.entities.find(i=>i.type==='reward'))
  const locked=search(grid,start,{lock:true})
  check(locked[key]>=0,'chiave oltre la porta o isolata')
  check(locked[objective]<0 && locked[exit]<0,'serratura aggirabile')
  check(locked[secret]>=0 && locked[reward]>=0,'segreto inaccessibile prima di D')
  const normal=search(grid,start,{hide:true})
  check([key,objective,exit].every(i=>normal[i]>=0),'segreto obbligatorio o uscita/missione murata')
  check(normal[reward]<0,'premio raggiungibile senza S')
  check(steps.filter(s=>normal[secret+s]>=0).length===1,'scorciatoia attraverso S')
  check(search(grid,start,{cut:objective})[exit]<0,'obiettivo aggirabile')
  const all=search(grid,start)
  for(let i=0;i<N;i++) if('.DS'.includes(grid[i])) check(all[i]>=0,'cella isolata '+i)
  const alt=alternative(grid,start,key)
  const path=search(grid,start,{mission:{key,objective,exit},stop:exit,hide:true})
  check(path && path.indexOf(key)<path.indexOf(door) && path.indexOf(door)<path.indexOf(objective),'ordine missione')
  // Scorta garantita adiacente. Stessa rotta di base con deviazioni di andata e ritorno.
  const supply=steps.map(s=>start+s).find(p=>items.get(p)?.type==='ammo')
  check(supply!==undefined,'manca scorta iniziale adiacente')
  if(path[1]!==supply) path.splice(1,0,supply,start)
  const detour=search(grid,key,{lock:true,stop:reward})
  const spend=path.slice()
  spend.splice(path.indexOf(key)+1,0,...detour.slice(1),...detour.slice(0,-1).reverse())
  return {path:path.map(point),alternative:alt,excursion:detour.map(point),
    save:simulate(path,items,false),buy:simulate(spend,items,true)}
}
if(main(import.meta.url)) {
  try {
    check(process.argv.length===3,'Uso: node valida.mjs prova/mappa.json')
    const proof=validate(JSON.parse(readFileSync(process.argv[2],'utf8')))
    console.log(JSON.stringify(proof))
  } catch(err) {console.error(err.message); process.exitCode=1}
}
