'use strict'
// Original Turbo 4 versus the current engine. The original shipped the
// v3 checksum format. Only re-encode the path, never change an ordinal.
const fs=require('node:fs')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const {spawnSync}=require('node:child_process')
const set=require('./fronts.json').concat(require('./additional.json')).filter(x=>x.n>=30)
const median=a=>a.slice().sort((x,y)=>x-y)[Math.floor(a.length/2)]
if(process.argv[2]==='case'){
 const idx=Number(process.argv[3]),k=Number(process.argv[4])
 const {n,m,E,shape}=set[idx]
 const load=prefix=>{
    const api=require(prefix+'/engine/turbo.cjs')
    assert.equal(api.backend,'native')
    const {native}=require(prefix+'/engine/backend.cjs')
    return (until=null,budget=k)=>{
       native.reset()
       const t=performance.now()
       const r=api.slice(n,m,E,null,budget,{local:true,until})
       const ms=performance.now()-t
       assert(!r.open&&!r.samples.length)
       return {r,ms}
    }
 }
 const old=load('../tests/pilot'),now=load('..')
 const pass=old().r
 const endpoint=pass.cursor&&pass.cursor.path
 const until=endpoint&&{v:4,path:endpoint,hash:createHash('sha256')
    .update(JSON.stringify(['turbo4',n,m,E,true,endpoint])).digest('hex')}
 function check(){
    const a=old()
    assert.deepEqual(a.r.cursor,pass.cursor)
    return a
 }
 function run(){
    const a=now(until,32768)
    assert(a.r.done&&a.r.cursor===null)
    return a
 }
 run()
 let pilot=[],v5=[],right
 for(let rep=0;rep<3;rep++){
    const [a,b]=(idx+rep)%2?[check(),run()]:[run(),check()].reverse()
    pilot.push(a.ms);v5.push(b.ms);right=b.r.tests
 }
 console.log(JSON.stringify({n,m,shape,k,endpoint,pilot,v5,left:pass.tests,right,
       before:median(pilot),after:median(v5)}))
}else{
 if(process.env.LOG)assert(!fs.existsSync(process.env.LOG))
 const out=[]
 for(let i=0;i<set.length;++i){
   let entry
   for(const k of [256,128,64]){
     const z=spawnSync(process.execPath,['--max-old-space-size=128',__filename,'case',i,k],
       {windowsHide:true,encoding:'utf8',timeout:8500})
     if(z.error?.code==='ETIMEDOUT')continue
     if(z.status!==0)throw Error([i,z.error,z.stderr].join(' '))
     entry=JSON.parse(z.stdout);break
   }
   assert(entry,'pilot timed out, case '+i)
   out.push(entry)
   console.log(entry.n,entry.m,entry.shape,entry.k,entry.before.toFixed(3),entry.after.toFixed(3),entry.left,entry.right)
   if(process.env.LOG)fs.writeFileSync(process.env.LOG,JSON.stringify({platform:process.platform,node:process.version,out},null,1)+'\n')
 }
}
