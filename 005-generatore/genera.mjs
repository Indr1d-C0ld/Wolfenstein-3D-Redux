import {mkdirSync,writeFileSync} from 'node:fs'
import {join} from 'node:path'
import {parseArgs} from 'node:util'
import {check,range,config,main,canonical} from './formato.mjs'
import {validate} from './valida.mjs'
import {svg} from './svg.mjs'

// Mulberry32, una sequenza per dominio e tentativo.
function stream(seed,attempt,tag) {
  let s=seed ^ Math.imul(attempt,0x9e3779b9) ^ tag
  return n=>{
    s=(s+0x6d2b79f5)|0
    let t=Math.imul(s^(s>>>15),1|s)
    t^=t+Math.imul(t^(t>>>7),61|t)
    return Math.floor(((t^(t>>>14))>>>0)*n/4294967296)
  }
}
function plan(r) {
  const roles=Array.from({length:16},(_,i)=>({
    0:'start',5:'storage',7:'objective',3:'exit',12:'secret'
  })[i] ?? (r(3)?'guard':'storage'))
  const gate=r(2)?9:13
  roles[gate]=roles[gate+1]='guard'
  const edges=[]
  const link=(a,b,tile='.')=>edges.push([a,b,tile])
  // Due rettangoli separati. Prima l'anello, poi crescita su frontiera.
  for(const [a,b] of [[0,1],[0,4],[1,5],[4,5]]) link(a,b)
  for(const side of [0,2]) {
    const candidates=[]
    for(let i=0;i<16;i++) {
      if((i&2)!==side || [3,12].includes(i)) continue
      for(const j of [i+1,i+4]) {
        if(j>=16 || (j&2)!==side || [3,12].includes(j)) continue
        if(!edges.some(([a,b])=>a===i && b===j)) candidates.push([i,j])
      }
    }
    const seen=new Set(side?[gate+1]:[0,1,4,5])
    while(seen.size<7) {
      const open=candidates.filter(([a,b])=>seen.has(a)!==seen.has(b))
      const [a,b]=open[r(open.length)]
      link(a,b)
      seen.add(a).add(b)
    }
    const chance=r(101)
    for(const [a,b] of candidates)
      if(!edges.some(([u,v])=>a===u && b===v) && r(100)<chance) link(a,b)
  }
  link(gate,gate+1,'D')
  link(r(2)?8:13,12,'S')
  link(7,3)
  return {roles,edges}
}
function build(seed,attempt,c) {
  const g=stream(seed,attempt,1), e=stream(seed,attempt,2), d=stream(seed,attempt,3)
  const {roles,edges}=plan(g)
  const rotation=g(4)
  function turn(x,y) {
    for(let i=0;i<rotation;i++) [x,y]=[63-y,x]
    return {x,y}
  }
  const tiles=Array.from({length:64},()=>Array(64).fill('#'))
  function put(x,y,tile) {
    const p=turn(x,y)
    tiles[p.y][p.x]=tile
  }
  const boxes=roles.map((role,i)=>{
    const x=i%4*16+7+g(3),y=(i>>2)*16+7+g(3)
    const w=3+g(3),h=3+g(3)
    for(let a=x-w;a<=x+w;a++) for(let b=y-h;b<=y+h;b++) put(a,b,'.')
    return {x,y,w,h,role}
  })
  // Corsie centrate sulla griglia, sempre comprese nel lato delle stanze.
  for(const [a,b,t] of edges) {
    const u=boxes[a],v=boxes[b], horizontal=Math.abs(a-b)===1
    const lo=horizontal?Math.min(u.x,v.x):Math.min(u.y,v.y)
    const hi=horizontal?Math.max(u.x,v.x):Math.max(u.y,v.y)
    const mid=Math.floor(hi/16)*16
    for(let k=lo;k<=hi;k++) {
      const lane=8+16*(horizontal?(a>>2):a%4)
      put(horizontal?k:lane,horizontal?lane:k,k===mid?t:'.')
    }
  }
  const rooms=boxes.map(({x,y,w,h,role},i)=>{
    const a=turn(x-w,y-h),b=turn(x+w,y+h)
    return {id:'r'+i,role,x:Math.min(a.x,b.x),y:Math.min(a.y,b.y),
      w:Math.abs(a.x-b.x)+1,h:Math.abs(a.y-b.y)+1}
  })
  const center=i=>turn(boxes[i].x,boxes[i].y)
  const spawn={...center(0),dir:'ESWN'[rotation]},key=center(5),exit=center(3)
  const objective=turn(56,boxes[7].y-boxes[7].h)
  const used=new Set([spawn,key,exit,objective].map(p=>64*p.y+p.x))
  const entities=[]
  for(const [i,{x,y,w,h,role}] of boxes.entries()) {
    // Coperture a coppie nei quadranti, lontane da soglie e corsie.
    const corners=[[-1,-1],[1,-1],[1,1],[-1,1]]
    const first=g(4), count=role==='guard'?2:role==='storage'?1:0
    for(let j=0;j<count;j++) {
      const [a,b]=corners[(first+2*j)%4]
      put(x+a*(w-1),y+b*(h-1),'X')
      put(x+a*w,y+b*(h-1),'X')
    }
    const free=[]
    for(let a=x-w;a<=x+w;a++) for(let b=y-h;b<=y+h;b++) {
      const p=turn(a,b)
      if(tiles[p.y][p.x]==='.' && !used.has(64*p.y+p.x)) free.push(p)
    }
    function add(type,extra={},random=e,index=random(free.length)) {
      const [p]=free.splice(index,1)
      check(p,'stanza piena')
      entities.push({type,...p,...extra})
    }
    if(i===0) add('ammo',{amount:24},e,free.findIndex(p=>p.x===turn(x+1,y).x && p.y===turn(x+1,y).y))
    if(role==='guard') {
      const n=1+e(2)
      for(let j=0;j<n;j++) {
        const [a,b]=corners[(first+2*j)%4]
        const p=turn(x+a*(w-1),y+b*(h-2))
        const index=free.findIndex(q=>p.x===q.x && p.y===q.y)
        check(index>=0,'copertura occupata')
        add('enemy',{},e,index)
      }
      if(e(2)) add('health',{amount:10})
    }
    if(role==='storage') {
      add('ammo',{amount:4+e(5)})
      add('health',{amount:20})
    }
    if(role==='objective') add('enemy')
    if(role==='secret') add('reward',{costAmmo:c.costAmmo})
    if(role==='exit') add('health',{amount:10})
    for(let j=0;j<6;j++) if(d(100)<c.density) add(j%3?'decor':'light',{},d)
  }
  return {schema:'wolf.piano.v1',generator:'1.0.0',seed,attempt,config:c,
    tiles:tiles.map(row=>row.join('')),spawn,key,objective,exit,rooms,entities,
    links:edges.map(([a,b,tile])=>({from:'r'+a,to:'r'+b,tile}))}
}
export function generate(seed,options={}) {
  range(seed,0,4294967295,'seed')
  const c={version:1,density:35,costAmmo:3,...options}
  config(c)
  return trySeed(seed,attempt=>{
    const map=build(seed,attempt,c)
    validate(map)
    return map
  })
}
export function trySeed(seed,make) {
  const reasons=[]
  for(let attempt=1;attempt<=16;attempt++) {
    try { return make(attempt) }
    catch(err) { reasons.push(attempt+' '+err.message) }
  }
  throw Error('Seme '+seed+' esaurito dopo 16 tentativi\n'+reasons.join('\n'))
}
if(main(import.meta.url)) {
  try {
    const options=Object.fromEntries(['seed','out','density','costAmmo'].map(k=>[k,{type:'string'}]))
    const {values:v}=parseArgs({options})
    check(v.out && /^\d+$/.test(v.seed),'Uso: node genera.mjs --seed 42 --out prova')
    const opts={}
    for(const k of ['density','costAmmo']) if(k in v) {
      check(/^\d+$/.test(v[k]),k+' invalido')
      opts[k]=Number(v[k])
    }
    const json=canonical(generate(Number(v.seed),opts))
    const map=JSON.parse(json),proof=validate(map)
    const preview=svg(map,proof)
    mkdirSync(v.out,{recursive:true})
    writeFileSync(join(v.out,'mappa.json'),json+'\n')
    writeFileSync(join(v.out,'anteprima.svg'),preview)
    console.log('Seme',map.seed,'tentativo',map.attempt,'passi',proof.path.length-1)
  } catch(err) { console.error(err.message); process.exitCode=1 }
}
