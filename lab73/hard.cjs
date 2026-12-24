'use strict'
// Exactly the intervals which neither side could finish at 12,000 nodes.
// Use the actual bounded production mode, including any second attempt.
const assert=require('node:assert/strict')
const points=require('./fringe.json')
const {next}=require('../lab72/cores.cjs')
const dense=require('../engine/dense67.cjs')
const compare=require('./result-731.json')
const hard=compare.results.filter(t=>!t.now.done&&!t.old.done).map(t=>t.id)
const limit=131072,batch=4096
function run(id,mode){
 const {root,here,start}=points.find(p=>p.root.dense67===id-1)
 const until=next(root,start)
 let cursor=here,tests=0,trials=0,stops=0,checks=0,done=false
 const t=performance.now()
 while(!done&&tests<limit){
   const out=dense.slice(root,cursor,Math.min(batch,limit-tests),{blocks73:mode,until,deferred:true})
   assert.equal(out.open,0)
   assert(out.done||out.tests>0)
   done=out.done
   cursor=out.cursor
   tests+=out.tests
   trials+=out.stats.trials73
   stops+=out.stats.timeouts73
   checks+=out.stats.checks73
 }
 return {id,done,tests,trials,checks,stops,ms:+(performance.now()-t).toFixed(2),path:cursor?.path??null}
}
if(process.argv[2]==='0'||process.argv[2]==='1'){
 const mode=Number(process.argv[2])
 for(const id of hard)console.log(JSON.stringify(run(id,mode)))
}else{
 const fs=require('node:fs')
 const report={platform:process.platform,node:process.version,batch,limit,all:hard.length}
 const results=hard.map(id=>({id}))
 for(const [name,file] of [['old',process.argv[2]],['now',process.argv[3]]]){
   const rows=fs.readFileSync(file,'utf8').trim().split('\n').map(s=>JSON.parse(s))
   assert.deepEqual(rows.map(t=>t.id),hard)
   rows.forEach(({id,...r},i)=>{results[i][name]=r})
   report[name]={closed:rows.filter(r=>r.done).map(r=>r.id),ms:+rows.reduce((v,r)=>v+r.ms,0).toFixed(2)}
 }
 const unsolved=results.filter(t=>!t.old.done&&!t.now.done)
 report.sameEnd=unsolved.filter(x=>JSON.stringify(x.old.path)===JSON.stringify(x.now.path)).map(x=>x.id)
 report.bothUnfinished=unsolved.map(t=>t.id)
 report.lost=results.filter(t=>t.old.done&&!t.now.done).map(t=>t.id)
 console.log(JSON.stringify({report,results},null,2))
}

