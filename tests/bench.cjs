'use strict'
// Cold proof caches, single thread, no reuse of previously solved dimensions.
// This measures the complete search kernel, excluding app / SQLite startup.
const fs=require('node:fs')
const reference=require('../engine/index.cjs')
const turbo=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
const assert=require('node:assert/strict')
function run(solver,n,m,{js=false}={}){
  native?.reset()
  const memo=new Map(),unknown=new Map()
  function put(map,key,reason,limit) {
    if(key.length>2048)return
    if(map.size>=limit)map.delete(map.keys().next().value)
    map.set(key,reason)
  }
  const hooks={js,
    local:true,
    lookup(rank,R){const k=JSON.stringify([rank,R]);return memo.get(k)||unknown.get(k)},
    record(rank,R,result){put(memo,JSON.stringify([rank,R]),result,24000)},
    onUnknown(rank,R){put(unknown,JSON.stringify([rank,R]),'unknown',12000)}
  }
  let tests=0,open=0,starts=0,hits=0,retries=0
  const t=performance.now()
  solver.generate(n,m,E=>{
    starts++
    let cursor=null
    do{
      const out=solver.slice(n,m,E,cursor,32768,hooks)
      retries+=out.stats.byRetry||0;tests+=out.tests;open+=out.open;cursor=out.cursor;hits+=out.stats.memoHits
      assert.equal(out.done,cursor===null)
    }while(cursor)
  })
  return {starts,tests,open,hits,retries,ms:+(performance.now()-t).toFixed(3)}
}
function main(){
  const dims=process.argv.slice(2).filter(x=>/^\d+x\d+$/.test(x)).map(d=>d.split('x').map(Number))
  if(!dims.length)dims.push([3,12],[4,7],[4,8],[5,6],[3,14])
  const rounds=Number(process.env.ROUNDS||1)
  for(const s of [reference,turbo])run(s,3,10)
  for(let round=0;round<rounds;round++)for(const [n,m] of dims){
    const t={round,n,m,backend:turbo.backend}
    if(round%2===1)t.turbo=run(turbo,n,m)
    if(!process.argv.includes('--fast'))t.reference=run(reference,n,m)
    if(round%2===0)t.turbo=run(turbo,n,m)
    if(t.reference){
      assert.equal(t.reference.open,0);assert.equal(t.turbo.open,0)
      t.speedup=+(t.reference.ms/t.turbo.ms).toFixed(2)
    }
    const line=JSON.stringify(t)
    console.log(line)
    if(process.env.RESULTS)fs.appendFileSync(process.env.RESULTS,line+'\n')
  }
}
if(require.main===module)main()
module.exports={run}
