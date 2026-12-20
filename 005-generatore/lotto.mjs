import {createHash} from 'node:crypto'
import {generate} from './genera.mjs'
import {canonical,check,main} from './formato.mjs'
import {validate} from './valida.mjs'

const hash=s=>createHash('sha256').update(s).digest('hex')
const inc=(h,k)=>{h[k]=(h[k]??0)+1}

// Contrai ciascuna sala in un vertice. Ogni componente esterna
// percorribile è un corridoio con esattamente due estremi.
export function topology(m) {
  const grid=m.tiles.join(''),room=new Int16Array(4096).fill(-1)
  m.rooms.forEach(({x,y,w,h},i)=>{
    for(let b=y;b<y+h;b++) room.fill(i,b*64+x,b*64+x+w)
  })
  const degrees=m.rooms.map(()=>0),edges=[],seen=new Set()
  const walk=p=>'.SD'.includes(grid[p])
  for(let i=0;i<4096;i++) {
    if(room[i]>=0 || seen.has(i) || !walk(i)) continue
    const ends=new Set(),q=[i]
    seen.add(i)
    for(const p of q) for(const n of [p-1,p+1,p-64,p+64]) {
      if(!walk(n)) continue
      if(room[n]>=0) ends.add(room[n])
      else if(!seen.has(n)) {seen.add(n);q.push(n)}
    }
    check(ends.size===2,'corridoio anomalo')
    const [a,b]=[...ends].sort((a,b)=>a-b)
    degrees[a]++; degrees[b]++
    edges.push(a+'-'+b)
  }
  return {cycles:edges.length-degrees.length+1,degrees,leaves:degrees.filter(d=>d===1).length,
    branches:degrees.filter(d=>d>=3).length,signature:edges.sort().join('/')}
}
function summary(a) {
  if(!a.length) return null
  return {min:Math.min(...a),mean:a.reduce((x,y)=>x+y,0)/a.length,max:Math.max(...a)}
}
export function batch() {
  const hashes=new Set(),structures=new Set(),profiles=new Set(),lengths=[],purchases=[]
  const result={total:1000,success:0,failures:[],maxAttempts:0,cycles:{},degrees:{},leaves:{},branches:{}}
  for(let seed=0;seed<1000;seed++) try {
    const run=()=>{
      const json=canonical(generate(seed)),m=JSON.parse(json)
      return {sha:hash(json),m,proof:validate(m)}
    }
    const a=run(),b=run()
    check(a.sha===b.sha,'hash diversi')
    const t=topology(a.m)
    for(const k of ['cycles','branches','leaves']) inc(result[k],t[k])
    for(const d of t.degrees) inc(result.degrees,d)
    structures.add(t.signature)
    profiles.add(t.degrees.sort().join(''))
    hashes.add(a.sha)
    lengths.push(a.proof.save.steps)
    purchases.push(a.proof.buy.steps)
    result.maxAttempts=Math.max(result.maxAttempts,a.m.attempt)
    result.success++
  } catch(err) { result.failures.push({seed,error:err.message}) }
  return {...result,save:summary(lengths),buy:summary(purchases),uniqueHashes:hashes.size,
    uniqueLabeledGraphs:structures.size,degreeProfiles:profiles.size,
    digest:hash([...hashes].join('\n'))}
}
if(main(import.meta.url)) {
  const report=batch()
  console.log(JSON.stringify(report,null,2))
  if(report.failures.length) process.exitCode=1
}
