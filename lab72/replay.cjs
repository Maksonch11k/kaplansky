'use strict'
// Read a consistent mirror, never the active writable database.
const {DatabaseSync}=require('node:sqlite')
const {createHash}=require('node:crypto')
const {resolve}=require('node:path')
const {slice}=require('../engine/turbo.cjs')
const {compatible,check}=require('../store.cjs')
const assert=require('node:assert/strict')
function compare(a,b){
 for(let i=0;i<Math.min(a.length,b.length);i++)if(a[i]!==b[i])return a[i]-b[i]
 return a.length-b.length
}
function snapshot(r){
 if(!r.import72||r.n!==10||r.m!==10)return {}
 const {rewind67}=require('../engine/dense67.cjs')
 const points=require('./points.json')
 const past=[]
 for(const {root,start} of points){
  const prefix=rewind67(root,start).path
  const task=r.tasks.find(t=>t.index===root.dense67)
  // Only count an interval when ALL remaining parts have crossed it.
  if(!task&&r.generated>root.dense67||task&&task.parts.every(p=>p.cursor&&
      compare(p.cursor.path.slice(0,prefix.length),prefix)>0))past.push(root.dense67+1)
 }
 return {doneSinceImport:r.done-r.import72.closed,testsSinceImport:r.tests-r.import72.tests,
         pastFrozenIntervals:past,prunedByCosets:r.stats.byCosets72||0}
}
const file=resolve(process.argv[2]||'state/last.sqlite')
const db=new DatabaseSync('file:'+file+'?immutable=1',{readOnly:true})
assert.equal(db.prepare('pragma quick_check').get().quick_check,'ok')
for(const {rec,digest} of db.prepare('select rec,digest from runs').all()){
 assert.equal(createHash('sha256').update(rec).digest('hex'),digest)
 const r=JSON.parse(rec)
 if(!r.lazy72)continue
 assert(compatible(r.version))
 check(r)
 let validated=0
 const n=Math.min(r.n,r.m),m=Math.max(r.n,r.m)
 for(const t of r.tasks)for(const p of t.parts){
  for(const cursor of [p.cursor,p.until])if(cursor){
    const same=slice(n,m,t.edges,cursor,1,{until:cursor})
    assert(same.done&&!same.tests&&!same.open)
    validated++
  }
 }
 console.log({id:r.id,version:r.version,status:r.status,done:r.done,tests:r.tests,validated,...snapshot(r)})
}
db.close()

