'use strict'
// One process. Warm the code and local cycle tables, clear all query memo
// maps at the beginning of each measurement. Use no external proof seeds.
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path')
const {createRequire}=require('node:module')
const home=path.resolve(__dirname,'..')
const source=[path.join(home,'engine','index.cjs'),path.join(__dirname,'v2','engine','turbo.cjs'),path.join(home,'engine','turbo.cjs')]
const load=(idx,cap)=>{
  const file=source[idx],req=createRequire(file)
  let engine
  if(cap){
    // Identical depth boundary for all versions. Do not count open leaves
    // or draw any exclusion inference from these partial measurements.
    const marker='const next=frame(map,true)'
    const text=fs.readFileSync(file,'utf8').replace('const limitForBench=0','const limitForBench='+cap)
    assert.equal(text.split(marker).length,2)
    const mod={exports:{}}
    Function('module','require',text.replace(marker,'const next=F.length>='+cap+'?{choices:[]}:frame(map,true)'))(mod,req)
    engine=mod.exports
  }else engine=req(file)
  const native=idx?req('./backend.cjs').native:null
  if(idx)assert.ok(native)
  return {engine,native}
}
function starts(n,m,count){
  const engine=load(2).engine, z=Number(engine.inventory(n,m).chosen)
  const list=[]
  count=Math.min(z,count)
  for(let i=0;i<count;i++)engine.enumerateRange(n,m,Math.floor((i+0.5)*z/count),1,E=>list.push(E))
  assert.equal(list.length,count)
  return list
}
function run(idx,n,m,cap,list){
  const {engine,native}=load(idx,cap)
  native?.reset()
  const memo=new Map(),unknown=new Map()
  function put(map,key,reason,limit) {
    if(key.length>2048)return
    if(map.size>=limit)map.delete(map.keys().next().value)
    map.set(key,reason)
  }
  const hooks={
    lookup(rank,R){const k=JSON.stringify([rank,R]);return memo.get(k)||unknown.get(k)},
    record(rank,R,result){put(memo,JSON.stringify([rank,R]),result,24000)},
    onUnknown(rank,R){put(unknown,JSON.stringify([rank,R]),'unknown',12000)}
  }
  let tests=0,open=0,roots=0,frontier=0,peak=0
  if(idx===2)hooks.local=true
  if(cap)hooks.onBranch=(_,d)=>{if(d===cap)frontier++}
  function visit(E){
    roots++
    let cur=null
    do{
      const out=engine.slice(n,m,E,cur,32768,hooks)
      tests+=out.tests;open+=out.open;cur=out.cursor
      peak=Math.max(peak,out.stats.maxDepth)
      assert.equal(out.done,cur===null)
    }while(cur)
  }
  const t=performance.now()
  if(cap)list.forEach(visit)
  else engine.generate(n,m,visit)
  const ms=+(performance.now()-t).toFixed(3)
  if(cap){assert.equal(roots,list.length);assert(peak<=cap)}
  else assert.equal(open,0)
  return {roots,tests,...(cap?{frontier,peak}:{open}),ms}
}
const deeper=process.argv.includes('--deeper')
const bounded=process.argv.includes('--bounded')
const sizes=deeper?[[4,15,10,28],[5,10,9,64],[6,10,9,96],[7,10,10,48],[8,10,11,32]]:bounded?[[4,15,8,28],[5,10,8,213],[6,10,8,384],[7,10,9,384],[8,10,10,384]]:
 [[3,12],[3,14],[4,7],[4,8],[4,9],[5,6]]
for(const i of [0,1,2]){run(i,3,10);run(i,4,6)}
for(let round=0;round<+(process.env.ROUNDS||1);round++)for(const [n,m,cap,count] of sizes){
  const row={n,m,round,cap:cap||null}
  const ids=['original','v2','v4']
  const list=cap?starts(n,m,count):null
  for(const idx of (round%2===0?[0,1,2]:[2,1,0]))row[ids[idx]]=run(idx,n,m,cap,list)
  row.vsOriginal=+(row.original.ms/row.v4.ms).toFixed(3)
  row.vsV2=+(row.v2.ms/row.v4.ms).toFixed(3)
  console.log(JSON.stringify(row))
  if(process.env.RESULTS)fs.appendFileSync(process.env.RESULTS,JSON.stringify(row)+'\n')
}
