import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {spawnSync} from 'node:child_process'
import {generate,trySeed} from './genera.mjs'
import {validate} from './valida.mjs'
import {canonical} from './formato.mjs'
import {topology} from './lotto.mjs'
import {svg} from './svg.mjs'

const change=(m,x,y,t)=>{m.tiles[y]=m.tiles[y].slice(0,x)+t+m.tiles[y].slice(x+1)}
const distance=(a,b)=>Math.abs(a.x-b.x)+Math.abs(a.y-b.y)
function negative(name,edit,re) {
  test(name,()=>{
    const m=generate(42)
    edit(m)
    assert.throws(()=>validate(m),re)
  })
}
negative('bordo',m=>change(m,0,1,'.'),/bordo/)
negative('riga corta',m=>m.tiles[1]='.',/tiles/)
negative('carattere estraneo',m=>change(m,1,1,'è'),/tiles/)
negative('seconda porta',m=>change(m,1,1,'D'),/non unica/)
negative('segreto assente',m=>change(m,7,16,'.'),/non unica/)
negative('posizioni coincidenti',m=>Object.assign(m.entities[0],m.key),/sovrapposizione/)
negative('stanze sovrapposte',m=>m.rooms.push({...m.rooms[0],id:'extra'}),/sovrapposte/)
negative('arredo sulla chiave',m=>change(m,m.key.x,m.key.y,'X'),/pavimento/)
negative('coordinate frazionarie',m=>m.exit.x=4.5,/intervallo/)
negative('chiave oltre D',m=>{m.key={x:7,y:34}},/oltre/)
negative('uscita murata',m=>change(m,47,56,'#'),/murata/)
negative('obiettivo evitabile',m=>{m.objective={x:7,y:40}},/obiettivo aggirabile/)
negative('S obbligatoria per la chiave',m=>{m.key={x:7,y:15}},/obbligatorio/)
negative('bypass D dal segreto',m=>{
  for(let y=10;y<=40;y++) change(m,2,y,'.')
  change(m,3,10,'.')
},/aggirabile/)
negative('ingresso laterale al premio',m=>{
  for(let y=14;y<=18;y++) change(m,6,y,'.')
  change(m,6,13,'.');change(m,6,19,'.')
  change(m,6,12,'.')
},/senza S/)
negative('ramo alternativo interrotto',m=>{change(m,55,14,'X');change(m,23,15,'X')},/alternativo/)
negative('munizioni nulle',m=>m.entities[0].amount=0,/amount/)
negative('cure negative',m=>m.entities.find(i=>i.type==='health').amount=-1,/amount/)
negative('costo non intero',m=>m.entities.find(i=>i.type==='reward').costAmmo=1.5,/costAmmo/)
negative('premio troppo caro per le scorte',m=>m.entities[0].amount=1,/insufficienti/)
negative('config incompatibile',m=>m.config.version=2,/config/)
negative('tentativi oltre limite',m=>m.attempt=17,/attempt/)

test('il grafo dichiarato è irrilevante',()=>{
  const m=generate(43),p=validate(m)
  m.links=[]
  assert.deepEqual(validate(m),p)
})
test('estremi e ordine delle proprietà',()=>{
  assert.equal(canonical(generate(4294967295,{density:0,costAmmo:8})),
    canonical(generate(4294967295,{costAmmo:8,density:0})))
  for(const seed of [-1,0.5,4294967296,'42']) assert.throws(()=>generate(seed))
  for(const c of [{density:101},{costAmmo:0},{other:2}]) assert.throws(()=>generate(42,c))
})
test('flusso cosmetico isolato',()=>{
  const core=m=>({...m,config:null,entities:m.entities.filter(i=>!['decor','light'].includes(i.type))})
  for(let i=0;i<32;i++) {
    const a=generate(i,{density:0}),b=generate(i,{density:100})
    assert.equal(b.entities.length-a.entities.length,96)
    assert.deepEqual(core(a),core(b))
    assert.deepEqual(validate(a),validate(b))
  }
})
test('andata e ritorno non duplicano raccolte e scontri',()=>{
  const m=generate(42,{density:0})
  m.entities.push({type:'ammo',x:7,y:15,amount:6},{type:'enemy',x:7,y:14})
  const {buy,save}=validate(m)
  assert.equal(buy.collected,save.collected+6)
  assert.equal(buy.kills,save.kills+1)
  assert.equal(buy.remaining,save.remaining+6-1-3)
  assert.equal(save.paid,0)
})
for(const seed of [42,43]) test('esempio e certificato '+seed,()=>{
  const file=name=>readFileSync(new URL('./esempi/'+seed+'/'+name,import.meta.url),'utf8')
  const m=generate(seed),p=validate(m)
  assert.equal(file('mappa.json'),canonical(m)+'\n')
  assert.equal(file('anteprima.svg'),svg(m,p))
  assert.equal(topology(m).cycles,m.links.length-m.rooms.length+1)
  for(const route of [p.path,p.alternative.first,p.alternative.second,p.excursion]) {
    route.forEach(({x,y},i)=>{
      assert.ok('.DS'.includes(m.tiles[y][x]))
      if(i) assert.equal(distance(route[i-1],route[i]),1)
    })
  }
  assert.ok(p.alternative.first.some(a=>!distance(a,p.alternative.cut)))
  assert.ok(p.alternative.second.every(a=>distance(a,p.alternative.cut)>0))
  assert.deepEqual(p.path.at(-1),m.exit)
  assert.ok(p.path.every(a=>m.tiles[a.y][a.x]!=='S'))
  const sequence=p.path.map(a=>!distance(a,m.key)?'K':!distance(a,m.objective)?'O':m.tiles[a.y][a.x]).join('')
  assert.match(sequence,/K.*D.*O/)
})
test('CLI restituiscono errore',()=>{
  for(const args of [['genera.mjs','--seed','-1','--out','prova'],['valida.mjs','README.md']]) {
    const p=spawnSync(process.execPath,args,{cwd:import.meta.dirname})
    assert.equal(p.status,1)
  }
})
test('limite di 16 tentativi e motivi per lo stesso seme',()=>{
  let calls=0
  assert.throws(()=>trySeed(91,n=>{
    calls++
    throw Error('guasto-'+n)
  }),err=>{
    assert.match(err.message,/Seme 91 esaurito/)
    assert.equal(err.message.split('\n').length,17)
    assert.match(err.message,/16 guasto-16$/)
    return true
  })
  assert.equal(calls,16)
})
