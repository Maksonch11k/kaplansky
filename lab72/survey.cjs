'use strict'
const {Worker,isMainThread,workerData,parentPort}=require('node:worker_threads')
const d=require('../engine/dense67.cjs')
const {performance:clock}=require('node:perf_hooks')
if(isMainThread){
 const q=[]
 d.enumerate(0,425,r=>q.push(r))
 const budget=+(process.argv[2]||16000),nw=+(process.argv[3]||6)
 const ids=process.argv[4]?.split(',').map(Number)
 const jobs=ids?ids.map(i=>q[i-1]):q
 for(let k=0;k<nw;k++){
   const w=new Worker(__filename,{workerData:budget})
   const next=()=>jobs.length?w.postMessage(jobs.shift()):w.terminate()
   w.on('message',msg=>{console.log(JSON.stringify(msg));next()})
   next()
 }
}else parentPort.on('message',root=>{
 const t=clock.now(),a=d.slice(root,null,workerData,{parallel:true,greedy:true,deferred:process.env.DIRECT!=='1',learning:false})
 parentPort.postMessage({id:1+root.dense67,name:root.key,done:a.done,pos:a.pos??1,ms:Math.round(clock.now()-t),...a.stats})
})

