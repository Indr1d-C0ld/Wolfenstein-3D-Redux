const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {chromium}=require('playwright-core')
const root=path.resolve(__dirname,'..'), orig=process.argv.includes('--originale')
const dir=orig?path.join(root,fs.readdirSync(root).find(n=>n.endsWith('grok-workspace'))):root
const url=require('node:url').pathToFileURL(path.join(dir,'004-vga/index.html')).href
;(async()=>{
 const b=await chromium.launch({executablePath:'/usr/bin/chromium',headless:true})
 try{
 const p=await b.newPage({viewport:{width:1440,height:940},offline:true})
 const out={chromium:b.version(),errors:[],requests:[]}
 p.on('pageerror',e=>out.errors.push(e.message))
 p.on('request',r=>{if(!r.url().startsWith('file:'))out.requests.push(r.url())})
 await p.goto(url)
 await p.click('#btn-ferma')
 async function prova(){
   await p.click('#btn-prova')
   await p.waitForFunction(()=>!document.querySelector('#stato-prova').innerText.includes('corso'))
   const righe=(await p.innerText('#report')).split('\n')
   return {ok:righe.filter(s=>s.startsWith('OK')).length,fail:righe.filter(s=>s.startsWith('NO')),valori:righe.slice(-6)}
 }
 out.sintetico=await prova()
 for(const [id,f] of [['dac','gamepal.dac'],['idx','pareti.idx']]){
  await p.setInputFiles('#file-'+id,path.join(root,'.re/run/lab',f))
  await p.waitForFunction(k=>LAB.stato[k]==='locale',id==='dac'?'originePalette':'origineTexture')
 }
 await p.click('#btn-solo-luce')
 out.locale=await prova()
 out.label=await p.innerText('#indicatore')
 const dac=[...fs.readFileSync(path.join(root,'.re/run/lab/gamepal.dac'))].map(v=>Math.floor(v*255/63))
 out.confronto=await p.evaluate(rgb=>{
   const cols=new Set()
   for(let i=0;i<768;i+=3)cols.add((rgb[i]<<16)+(rgb[i+1]<<8)+rgb[i+2])
   const counts={canali:rgb.filter((v,i)=>LAB.stato.rgb[i]!==v).length}
   for(const id of ['canvas-a','canvas-b']){
    const c=document.getElementById(id),a=c.getContext('2d').getImageData(0,0,c.width,c.height).data
    let bad=0
    for(let i=0;i<a.length;i+=4)bad+=!cols.has((a[i]<<16)+(a[i+1]<<8)+a[i+2])
    counts[id]=bad
   }
   return counts
 },dac)
 await p.locator('#canvas-b').screenshot({path:path.join(root,'.re',orig?'grok.png':'lab.png')})
 await p.click('#btn-tempi')
 await p.waitForFunction(()=>document.querySelector('#stato-prova').innerText.includes('Mediana'))
 out.tempi=await p.innerText('#stato-prova')
 if(!orig){
  assert.deepEqual(out.confronto,{canali:0,'canvas-a':0,'canvas-b':0})
  assert.equal(out.locale.ok,56)
  const capture=async (name,id='canvas-b')=>{
    await p.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r(true)))))
    const data=await p.evaluate(k=>document.getElementById(k).toDataURL(),id)
    fs.writeFileSync(path.join(root,'.re/'+name+'.png'),Buffer.from(data.split(',')[1],'base64'))
  }
  await capture('web004A','canvas-a')
  await capture('web004B')
  await p.click('#btn-classica')
  await capture('web004R')
  await p.click('#fx-distanza')
  await capture('web004D')
  await p.click('#btn-solo-luce')
  await p.click('#fx-occlusione')
  await capture('web004O')
  await p.click('#btn-tutti')
  await p.keyboard.down('w')
  await p.waitForFunction(()=>LAB.stato.cam.x>5.6)
  await p.keyboard.up('w')
  await p.keyboard.press('r')
  assert.equal(await p.evaluate(()=>LAB.stato.cam.x),5.5)
  await p.fill('#pagina','105')
  await p.locator('#pagina').blur()
  await p.click('#btn-applica')
  assert.equal(await p.evaluate(()=>LAB.stato.pagine.muro),105)
  for(const seed of [42,43]){
   await p.setInputFiles('#piano',path.join(root,'005-generatore/esempi',String(seed),'mappa.json'))
   await p.waitForFunction(n=>LAB.stato.mappa.seed===n&&LAB.stato.mappa.rooms.length===16,seed,{timeout:3500})
   out[seed]=await p.evaluate(()=>[__controlsTest.getPose(),LAB.stato.mondo.luci.length])
   await capture('web'+seed)
   const m=JSON.parse(fs.readFileSync(path.join(root,'005-generatore/esempi',String(seed),'mappa.json')))
   const v={N:[0,-1],E:[1,0],S:[0,1],W:[-1,0]}[m.spawn.dir]
   assert.deepEqual(out[seed][0],{x:m.spawn.x+.5,y:m.spawn.y+.5,dirX:v[0],dirY:v[1]})
  }
  await p.setInputFiles('#piano',{name:'errata.json',mimeType:'application/json',buffer:Buffer.from('{}')})
  await p.waitForFunction(()=>document.querySelector('#origine-mappa').textContent.includes('fallita'))
  assert.equal(await p.evaluate(()=>LAB.stato.mappa.seed),43)
  await p.click('#originale')
  assert.equal(await p.evaluate(()=>LAB.stato.cam.x),5.5)
  assert.deepEqual(out.errors,[]);assert.deepEqual(out.requests,[])
  out.extra='Movimento e reset, pagina 105, import 42/43, rifiuto JSON errato e ripristino superati'
 }
 console.log(JSON.stringify(out,null,2))
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
