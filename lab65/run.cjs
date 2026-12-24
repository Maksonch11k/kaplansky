'use strict'
// A serial stream per backend. Initialization, proof generation and updates are timed.
// First/last determine the suite by index. Only the catalogue consistency check is external.
const fs=require('node:fs'),path=require('node:path'), assert=require('node:assert/strict')
const name=process.argv[2]||'stars', source=require('./data/'+name+'.json')
const start=Number(process.env.FIRST||0), count=Number(process.env.COUNT||source.length)
const tasks=source.slice(start,start+count)
const roots=process.argv.slice(3)
if(!roots.length)roots.push(process.env.REF)
const versions=roots.map(r=>{
 const dir=path.resolve(r), {native}=require(dir+'/engine/backend.cjs')
 const solver=require(dir+'/engine/turbo.cjs'),{attach}=require(dir+'/transfer/archive.cjs')
 assert(native?.walk)
 return {dir,native,solver,attach}
})
const digest=t=>require('crypto').createHash('sha256').update(JSON.stringify(t)).digest('hex')
const emit=r=>console.log(JSON.stringify(r))
const stamp=()=>[process.cpuUsage(),performance.now()]
const elapsed=([a,b])=>{const z=process.cpuUsage(a);return {cpu:(z.system+z.user)/1e3,ms:performance.now()-b}}
if(!process.env.NOCATALOG)for(let {n,m,i,E} of tasks){
 let e
 versions[0].solver.enumerateRange(n,m,i,1,x=>e=x);assert.deepEqual(E,e)
}
for(let j=0;j<versions.length;j++){
 const {native,attach,dir}=versions[j]
 if(process.env.VARIANTS)process.env.KAP_MINING65=process.env.VARIANTS.split(",")[j]
 const timer=stamp()
 assert.equal(native.reset(),0);assert.equal(attach(native),383271)
 emit({name,v:j,dir,init:true,digest:digest(tasks),...elapsed(timer)})
}
for(let [pos,t] of tasks.entries()){
 const {n,m,E,i}=t
 for(let v=0;v<versions.length;v++){
   const j=(v+pos+Number(process.env.REVERSE||0))%versions.length
   const {solver,native,attach}=versions[j]
   const timer=stamp()
   if(process.env.RESTART&&pos>0&&!(pos%Number(process.env.RESTART))){native.reset();attach(native)}
   let cursor=null,stats={},calls=0,steps=0
   do{
     const r=solver.slice(n,m,E,cursor,16384,{local:true,joint:true})
     assert.equal(r.done,!r.cursor);assert(!r.open&&!r.samples.length)
     if(r.cursor)assert.notDeepEqual(cursor,r.cursor)
     for(const [k,v] of Object.entries(r.stats))if(k.startsWith('joint')||k.startsWith('learn')||k==='byJoint')stats[k]=(stats[k]||0)+v
     cursor=r.cursor;steps+=r.tests;calls++
     if(calls>100&&elapsed(timer).cpu>180000)throw Error('budget exceeded: '+JSON.stringify(t))
   }while(cursor)
   const times=elapsed(timer)
   if(stats.byJoint)assert.equal(steps,1)
   let detail={}
   if(native.mining65){let q=new Int32Array(32);native.mining65(q);detail={learn:Array.from(q)}}
   emit({name,n,m,i,pos:pos+start,v:j,digest:digest(t),steps,calls,...stats,...detail,...times,rss:process.memoryUsage.rss()})
 }
}
