'use strict'
// node lab/paired64.cjs /path/to/old-build 3 [sets...] > /tmp/paired.jsonl
// Same original v4 cursor endpoints. No SQLite, server, depth cut or live data.
const path=require('node:path'), assert=require('node:assert/strict')
const {createHash}=require('node:crypto')
const sha=x=>createHash('sha256').update(JSON.stringify(x)).digest('hex')
const load=root=>{
  const {native}=require(path.join(root,'engine/backend.cjs'))
  assert(native?.walk)
  return {root,native,version:require(path.join(root,'package.json')).version,
    solver:require(path.join(root,'engine/turbo.cjs')),attach:require(path.join(root,'transfer/archive.cjs')).attach}
}
const old=load(path.resolve(process.argv[2])), now=load(process.cwd())
const rounds=Number(process.argv[3]||3)
assert(Number.isInteger(rounds)&&rounds>=1)
const sets=process.argv.slice(4)
if(!sets.length)sets.push('live63','hold63','live55','live52','three','cases63','long')
function tasks(name){
  if(name==="holdout64")return require(process.cwd()+"/lab/holdout64.json")
  if(name==='three')return require(process.cwd()+'/lab/live53.json').filter(t=>t.n===3)
  if(name==='extended')return ['holdout','extra','deep'].flatMap(source=>
    require('./'+source+'.json').flatMap(({n,m})=>tasks(source+n+'x'+m)))
  const spec=/^(holdout|extra|deep)(\d+)(?:x(\d+))?$/.exec(name)
  if(spec)return require('./'+spec[1]+'.json').find(q=>q.n===+spec[2]&&(!spec[3]||q.m===+spec[3])).items.map(([n,m,i,start,end])=>{
    let E
    old.solver.enumerateRange(n,m,i,1,edges=>{E=edges})
    assert(E)
    now.solver.enumerateRange(n,m,i,1,edges=>assert.deepEqual(E,edges))
    return {n,m,E,start,end,i}
  })
  return require(name.startsWith('/')?name+'.json':process.cwd()+'/lab/'+name+'.json')
}
function measure(v,t){
  const {n,m,E}=t
  const mark=p=>p?.length?{v:4,path:p,hash:sha(['turbo4',n,m,E,true,p])}:null
  let cursor=t.from||mark(t.start),until=t.until||mark(t.end),calls=0
  const input=sha([n,m,E,cursor,until]),stat={nodes:0,open:0}
  const prior=process.cpuUsage(),begin=performance.now()
  do{
    const z=v.solver.slice(n,m,E,cursor,65536,{local:true,until})
    assert.equal(z.done,!z.cursor)
    assert(!z.open&&!z.samples.length)
    if(z.cursor)assert.notDeepEqual(z.cursor,cursor)
    stat.nodes+=z.tests
    for(const k of ['byTail','byPacking','byShift','byDifference','byCoverage','byRule','directTrials','tailProbes','tailHits'])
      stat[k]=(stat[k]||0)+(z.stats[k]||0)
    cursor=z.cursor
    assert(++calls<256)
  }while(cursor)
  const cpu=process.cpuUsage(prior)
  return {input,ms:performance.now()-begin,cpu:(cpu.user+cpu.system)/1e3,...stat}
}
for(const set of sets){
  const suite=tasks(set)
  assert(suite.length)
  for(let round=0;round<rounds;round++){
    for(const v of [old,now]){
      v.native.reset()
      assert.equal(v.attach(v.native),383271)
    }
    for(const [index,t] of suite.entries()){
      const {n,m}=t
      const run={set:path.basename(set),n,m,index,round,old:old.version,now:now.version}
      for(const k of ((index+round)%2?['nowRun','oldRun']:['oldRun','nowRun']))
        run[k]=measure(k==='nowRun'?now:old,t)
      assert.equal(run.oldRun.input,run.nowRun.input)
      console.log(JSON.stringify(run))
    }
  }
}
