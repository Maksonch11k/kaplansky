'use strict'
// Compare complete queues. The short interval benchmark has no authority
// to set a closed flag, skip a root, or advance a production cursor.
const fs=require('node:fs')
const {resolve,basename}=require('node:path')
const {DatabaseSync}=require('node:sqlite')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const {check,compatible}=require('../store.cjs')
const {next}=require('../lab72/cores.cjs')
const points=require('./fringe.json')
const sha=x=>createHash('sha256').update(x).digest('hex')
function cmp(a,b){
  for(let i=0;i<Math.min(a.length,b.length);i++)if(a[i]!==b[i])return a[i]-b[i]
  return a.length-b.length
}
function snapshot(file){
  const filename=resolve(file)
  const db=new DatabaseSync('file:'+filename+'?immutable=1',{readOnly:true})
  let r
  try{
    assert.equal(db.prepare('pragma quick_check').get().quick_check,'ok')
    for(const {rec,digest} of db.prepare('select rec,digest from runs').all()){
      const run=JSON.parse(rec)
      if(!run.import72||run.n!==10||run.m!==10)continue
      assert.equal(sha(rec),digest)
      assert(!r)
      r=run
    }
  }finally{db.close()}
  assert(r&&compatible(r.version))
  check(r)
  assert.equal(r.total,425)
  assert.equal(r.generated,r.total)
  const left=new Map(r.tasks.map(t=>[1+t.index,t]))
  assert.equal(left.size,r.tasks.length)
  assert.equal(left.size+r.done,r.total)
  return {r,left}
}
const frozen='state/before-722.sqlite'
assert.equal(sha(fs.readFileSync(frozen)),'4b3c4fe6c293a645f65264a46df716b8d0b41cc2c3a0fc5a0768bc1a9c33e965')
let previous=snapshot(frozen),base=previous.r
assert.equal(previous.left.size,points.length)
assert.equal(new Set(points.map(p=>p.root.dense67)).size,points.length)
const intervals=points.map(({root,start,here})=>{
  const id=root.dense67+1,task=previous.left.get(id)
  assert.deepEqual(task.edges,root)
  assert.equal(task.parts.length,1)
  assert.deepEqual(task.parts[0].cursor,here)
  assert.equal(task.parts[0].until,null)
  assert.deepEqual(here.path.slice(0,start.path.length),start.path)
  const stop=next(root,start).path
  assert(cmp(here.path,stop)<0)
  return {id,stop}
})
const files=process.argv.slice(2)
for(const file of files.length?files:['state/before-73.sqlite','state/last.sqlite']){
  const {r,left}=snapshot(file)
  assert.equal(r.id,base.id)
  assert(r.tests>=previous.r.tests)
  const changed=[],closed=[],unpassed=[]
  for(const [id,t] of left){
    assert(previous.left.has(id))
    const old=previous.left.get(id)
    assert.deepEqual(t.edges,old.edges)
    const earliest=t=>t.parts.map(p=>p.cursor.path).sort(cmp)[0]
    const c=cmp(earliest(t),earliest(old))
    assert(c>=0)
    if(c>0)changed.push(id)
  }
  for(const [id] of previous.left)if(!left.has(id))closed.push(id)
  assert.equal(r.done,previous.r.done+closed.length)
  for(const {id,stop} of intervals)if(left.get(id)?.parts.some(p=>cmp(p.cursor.path,stop)<0))unpassed.push(id)
  console.log(JSON.stringify({checkpoint:basename(file),time:r.updatedAt,checks:r.tests,done:r.done,
    remaining:left.size,candidates:r.open,newlyClosed:closed,advanced:changed,
    intervalsPassed:intervals.length-unpassed.length,intervalsStillPending:unpassed.length}))
  previous={r,left}
}

