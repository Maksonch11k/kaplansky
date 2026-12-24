'use strict'
// node independent64.cjs /path/to/6.2.1 /path/to/6.4 4
const path=require('node:path'),fs=require('node:fs'),assert=require('node:assert/strict')
const digest=x=>require('node:crypto').createHash('sha256').update(x).digest('hex')
const sha=x=>digest(JSON.stringify(x))
function load(root){
  root=path.resolve(root)
  const {native}=require(path.join(root,'engine/backend.cjs'))
  assert(native?.walk)
  return {native,solver:require(path.join(root,'engine/turbo.cjs')),
          version:require(path.join(root,'package.json')).version,
          addon:digest(fs.readFileSync(path.join(root,'native/kap.node'))),
          attach:require(path.join(root,'transfer/archive.cjs')).attach}
}
const old=load(process.argv[2]),now=load(process.argv[3]),rounds=Number(process.argv[4]||4)
const reserve=process.argv[5]==='reserve'
const intervals=reserve||process.argv[5]==='intervals'
const suite=reserve?require('./independent-reserve64.json'):intervals?require('./independent-intervals64.json'):require('./independent64.json')
assert(Number.isInteger(rounds)&&rounds>0)
for(const v of [old,now]){
  v.native.reset();assert.equal(v.attach(v.native),383271)
  for(const {n,m,E,i,from,until} of suite){
    let edges
    v.solver.enumerateRange(n,m,i,1,x=>{edges=x})
    assert.deepEqual(E,edges)
    if(intervals)assert.equal(from,null)
    else {
      assert(from.path.length)
      const p=from.path.slice()
      p[p.length-1]++
      assert.deepEqual(p,until.path)
    }
    for(const c of [from,until].filter(Boolean)){
      assert.equal(c.v,4);assert.equal(c.hash,sha(['turbo4',n,m,E,true,c.path]))
      const z=v.solver.slice(n,m,E,c,1,{local:true,until:c})
      assert(z.done&&!z.cursor&&!z.tests&&!z.open&&!z.samples.length)
    }
  }
}
function measure(v,{n,m,E,from,until}){
  let cursor=from,calls=0,nodes=0
  const stats={}
  const begin=performance.now(),prior=process.threadCpuUsage()
  do{
    const z=v.solver.slice(n,m,E,cursor,65536,{local:true,until})
    assert.equal(z.done,!z.cursor)
    assert(!z.open&&!z.samples.length)
    if(z.cursor)assert.notDeepEqual(z.cursor,cursor)
    nodes+=z.tests
    for(const [k,value] of Object.entries(z.stats))if(typeof value==='number')
      stats[k]=k==='maxDepth'?Math.max(stats[k]||0,value):(stats[k]||0)+value
    cursor=z.cursor
    assert(++calls<32)
  }while(cursor)
  const cpu=process.threadCpuUsage(prior)
  assert(nodes)
  return {ms:performance.now()-begin,cpu:(cpu.user+cpu.system)/1e3,nodes,calls,stats}
}
for(let round=0;round<rounds;round++){
  for(const v of [old,now]){v.native.reset();assert.equal(v.attach(v.native),383271)}
  for(const [index,t] of suite.entries()){
    const {n,m,i}=t
    const row={n,m,i,index,round,input:sha(t),old:old.version,now:now.version,
               oldAddon:old.addon,nowAddon:now.addon,node:process.version}
    for(const k of ((index+round)%2?['nowRun','oldRun']:['oldRun','nowRun']))
      row[k]=measure(k==='nowRun'?now:old,t)
    console.log(JSON.stringify(row))
  }
}
