'use strict'
// Time two versions sequentially, interval by interval. Both have isolated
// private caches and see the same start order. No user DB or live service.
function release(v){
 if(v==='pilot'||v==='5')return path.resolve(__dirname,v==='pilot'?'../tests/pilot':'..')
 assert.equal(v,'46')
 return path.resolve(process.env.V46||path.resolve(__dirname,'../../general_turbo46_release'))
}
const {Worker}=require('node:worker_threads')
const {once}=require('node:events')
const fs=require('node:fs'),path=require('node:path')
const {createHash}=require('node:crypto'),os=require('node:os'),assert=require('node:assert/strict')
const seed=require(path.join(release('5'),'transfer','seed.json')).items.map(([r,R,t])=>[JSON.stringify([r,R]),t,'6×10'])
function mark(v,{n,m,E},p){
 if(!p)return null
 const old=v==='pilot'
 const data=old?['turbo3',n,m,E,p]:['turbo4',n,m,E,true,p]
 return {path:p,v:old?3:4,hash:createHash('sha256').update(JSON.stringify(data)).digest('hex')}
}
async function memory(limit) {
 for(let i=0;i<180&&os.freemem()/2**20<limit;i++)await new Promise(r=>setTimeout(r,500))
 assert(os.freemem()/2**20>=limit,'insufficient memory')
}
function client(v,n,m,mode,round){
 const w=new Worker(path.join(release(v),'worker.cjs'),{env:{...process.env,KAP_REQUIRE_NATIVE:'1'},
   workerData:{role:'search',n,m,ms:240,maxMemo:24000,origin:n+'×'+m,seed:seed.length},
   resourceLimits:{maxOldGenerationSizeMb:144,maxYoungGenerationSizeMb:16}})
 async function call(task,delta=[]){
    const waiting=once(w,'message')
    w.postMessage({task,delta})
    return (await waiting)[0]
 }
 return {
   close:async()=>await w.terminate(),
   async warm(x){
    const p=mark(v,x,x.end||x.start)
    const z=await call({edges:x.E,key:1,index:x.i,cursor:p,until:p},seed)
    assert.equal(z.tests,0)
   },
   async solve(x){
    let cursor=mark(v,x,x.start)
    const until=mark(v,x,x.end)
    const row={n,m,mode,i:x.i,v,round,ms:0,calls:0,tests:0,open:0,depth:0,
              byNormal:0,byAtlas:0,byChart:0,byStar:0,byPolynomial:0,byOverlap:0,inherited:0,diff:0,overlay:0,jump:0,deferred:0,alias:0,covered:0,residual:0,shortcut:0}
    const start=performance.now()
    do{
     const r=await call({edges:x.E,key:1,index:x.i,cursor,until})
     assert.equal(r.open,0);assert(!r.samples.length)
     assert.equal(!r.cursor,r.done)
     if(r.cursor)assert.notDeepEqual(r.cursor,cursor)
     cursor=r.cursor
     row.calls++
     assert(row.calls<4096)
     row.tests+=r.tests;row.open+=r.open
     const a=r.stats
     row.depth=Math.max(row.depth,a.maxDepth)
     for(const k of ['byNormal','byAtlas','byChart','byStar','byPolynomial','byOverlap'])row[k]+=a[k]||0
     row.inherited+=a.byInherited||0;row.diff+=a.byDifference||0;row.overlay+=a.byOverlay||0
     row.jump+=a.byJump||0;row.deferred+=a.deferred||0;row.alias+=a.byAlias||0
     row.covered+=a.byCoverage||0;row.residual+=a.byResidual||0;row.shortcut+=a.shortcut||0
    }while(cursor)
    row.ms=performance.now()-start
    return row
   }
 }
}
async function run(mode,base,round,n,group,log){
 await memory(840)
 const m=group[0].m
 const order=[base,'5']
 if(round%2)order.reverse()
 const clients=[],out=[]
 try{
   for(const v of order){
    const c=client(v,n,m,mode,round)
    clients.push(c)
    await c.warm(group.find(x=>x.end||x.start))
   }
   for(let j=0;j<group.length;j++){
     await memory(600)
     const first=j%2
     for(const k of [first,1-first])out.push(await clients[k].solve(group[j]))
   }
 }finally{for(const c of clients)await c.close()}
 const sum=(v,k)=>out.reduce((t,x)=>t+(x.v===v?x[k]:0),0)
 console.log(mode,round,n,m,base,'ms',sum(base,'ms').toFixed(1),sum('5','ms').toFixed(1),'speed',(sum(base,'ms')/sum('5','ms')).toFixed(3),'nodes',sum(base,'tests'),sum('5','tests'))
 fs.appendFileSync(log,out.map(x=>JSON.stringify(x)+'\n').join(''))
}
async function main(){
 const base=process.env.BASE||'46',rounds=+(process.env.ROUNDS||6),log=process.env.LOG||'paired.jsonl'
 assert(!fs.existsSync(log),'choose an unused LOG filename')
 const modes=process.argv.slice(2)
 for(let r=0;r<rounds;r++)for(const n of r%2?[5,4]:[4,5])for(const mode of modes){
  const group=require('./'+mode+'.json').filter(x=>x.n===n)
  if(!group.length)continue
  if(Math.floor(r/2)%2)group.reverse()
  await run(mode,base,r,n,group,log)
 }
}
main().catch(e=>{console.error(e);process.exitCode=1})
