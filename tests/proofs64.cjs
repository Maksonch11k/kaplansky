'use strict'
// Trigger just the outer answer. Do not mix it with measurements of DFS.
const assert=require('node:assert/strict')
const {spawnSync}=require('node:child_process')
const {Jobs,estimate}=require('../jobs.cjs')
const {inventory}=require('../engine/turbo.cjs')
const {version}=require('../store.cjs')
const enumerate=process.env.KAP_ENUMERATE==='1'
function empty(){
  return {load:()=>new Map(),save:()=>{},snapshot:()=>{},memo:new Map(),compact:()=>{}}
}
for(const [n,m]of [[3,20],[3,36],[4,14],[4,15],[5,12]]){
  const count=Number(inventory(n,m).chosen)
  assert(count>0)
  for(const [a,b]of [[n,m],[m,n]]){
    const t=estimate(a,b)
    if(enumerate){
      assert.equal(t.reason,null)
      assert.equal(t.total,count)
      continue
    }
    assert.equal(t.total,0)
    assert.match(t.reason,n===5?/FIVE12_RU/:/SUPPORT64_RU/)
    const jobs=new Jobs(empty())
    const {id}=jobs.start({n:a,m:b,workers:1})
    const r=jobs.runs.get(id)
    assert.equal(r.status,'excluded')
    assert.equal(r.tests,0)
    assert.equal(r.reason,t.reason)
    assert.equal(r.version,version)
    assert.equal(r.open,0)
    assert.equal(r.generated,0)
    // An imported paused run must go through the ordinary planner.
    const copy=new Jobs(empty())
    const paused={...structuredClone(r),status:'paused',reason:null,tests:123,total:null,ordered:null}
    copy.runs.set(id,paused)
    let fresh
    copy.activate=(old,newRequest=false)=>{assert.equal(old,paused);fresh=newRequest}
    assert.equal(copy.start({n:a,m:b,workers:1}).id,id)
    assert.equal(fresh,false)
    assert.equal(paused.tests,123)
  }
}
for(const [n,m] of [[3,38],[4,16],[5,14],[6,10],[6,12],[7,10]])assert.equal(estimate(n,m).reason,null)
if(!process.argv.includes('--child')){
  const alt=spawnSync(process.execPath,[__filename,'--child'],{
    env:{...process.env,KAP_ENUMERATE:enumerate?'0':'1'},stdio:'inherit',windowsHide:true})
  assert.equal(alt.status,0)
  console.log('Fresh summaries, both orientations, paused lookup and explicit enumeration OK')
}
