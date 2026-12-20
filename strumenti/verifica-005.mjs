import {generate} from '../005-generatore/genera.mjs'
import assert from 'node:assert/strict'
const id=({x,y})=>64*y+x
let vertical=0
for(let seed=0;seed<1000;seed++){
  const m=generate(seed),a=m.tiles.join(''),door=a.indexOf('D')
  const solid=i=>a[i]==='#'
  const v=solid(door-64)&&solid(door+64),h=solid(door-1)&&solid(door+1)
  assert(v!==h,'stipiti '+seed)
  vertical+=Number(v)
  function fill(walls){
    const reached=new Set([id(m.spawn)])
    for(const i of reached) for(const n of [i-64,i+64,i-1,i+1]) if(!walls.includes(a[n])) reached.add(n)
    return reached
  }
  const closed=fill('#XDS'),open=fill('#XS'),secret=fill('#XD')
  assert(closed.has(id(m.key))&&!secret.has(id(m.exit))&&!secret.has(id(m.objective)),String(seed))
  assert(open.has(id(m.exit))&&open.has(id(m.objective)),String(seed))
  const reward=id(m.entities.find(e=>e.type==='reward'))
  assert(!open.has(reward)&&secret.has(reward),String(seed))
}
console.log('1000 semi conformi. Porte verticali',vertical,'orizzontali',1000-vertical)
