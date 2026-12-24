const path=require('node:path'), assert=require('node:assert/strict')
const {createHash}=require('node:crypto')
const sha=x=>createHash('sha256').update(JSON.stringify(x)).digest('hex')
const v={native:require('./native/kap.node'),solver:require('./engine/turbo.cjs'),attach:require('./transfer/archive.cjs').attach}
function measure(v,t){
  const {n,m,E}=t
  const mark=p=>p?.length?{v:4,path:p,hash:sha(['turbo4',n,m,E,true,p])}:null
  let cursor=t.from||mark(t.start),until=t.until||mark(t.end),calls=0
  const input=sha([n,m,E,cursor,until]),stat={nodes:0,open:0}
  const prior=process.cpuUsage(),begin=performance.now()
  do{
    const z=v.solver.slice(n,m,E,cursor,65536,{local:true,until,})
    assert.equal(z.done,!z.cursor)
    assert(!z.open&&!z.samples.length)
    if(z.cursor)assert.notDeepEqual(z.cursor,cursor)
    stat.nodes+=z.tests
    for(const k of ['familyChecks','familyProjected','familyProofs','familyLearned','familyReused','familyDirectSaved','byTail','byPacking','byShift','byDifference','byCoverage','byRule','directTrials','tailProbes','tailHits'])
      stat[k]=(stat[k]||0)+(z.stats[k]||0)
    cursor=z.cursor
    assert(++calls<256)
  }while(cursor)
  const cpu=process.cpuUsage(prior)
  return {input,ms:performance.now()-begin,cpu:(cpu.user+cpu.system)/1e3,...stat}
}
const u={native:require('./native/second.node'),solver:require('./engine2/turbo.cjs'),attach:v.attach}
for(let round=0;round< +(process.env.ROUNDS||1);++round)
for(const name of (process.env.SETS||'live63 live55 cases63').split(' ')){
let rows=require('./lab/'+(name==='three'?'live53':name)+'.json')
if(name==='three')rows=rows.filter(t=>t.n===3)
for(const a of [v,u]){process.env.KAP_PROJECT65=a===u?process.argv[2]:"0";a.native.reset();a.attach(a.native)}
for(let [i,t] of rows.entries()){
 if(process.env.N&&t.n!==+process.env.N)continue
 if(t.n===6&&t.m===12&&!process.env.ALL)continue
 let rec={round,name,i,n:t.n,m:t.m}
 for(const code of ((i+round)%2?[1,0]:[0,1])){
   const active=code?u:v
   const c1=new Int32Array(6),c2=new Int32Array(6)
   const budget=active.native.project65(c1)
   assert.equal(budget,code?(+process.argv[2]===1?65536:+process.argv[2]):0)
   rec[code]=measure(active,t)
   active.native.project65(c2)
   rec[code].project=Array.from(c2,(x,i)=>x-c1[i])
 }
 assert.equal(rec[0].input,rec[1].input)
 console.log(JSON.stringify(rec))
}}
