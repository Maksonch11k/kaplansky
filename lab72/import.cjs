'use strict'
// A narrow, read-only conversion of the pinned, paused 6.7.1 experiment.
// Refuse any other input, split task, candidate, or existing destination.
const {DatabaseSync}=require('node:sqlite')
const {createHash,randomUUID}=require('node:crypto')
const path=require('node:path'),fs=require('node:fs'),assert=require('node:assert/strict')
const {Store,check,version}=require('../store.cjs')
const d=require('../engine/dense67.cjs')
const source=path.resolve(__dirname,'../../../turbo67/Turbo67/state/last.sqlite')
const id='4a56bbd2-31e6-4d5a-b261-539911a297c2'
function read(){
 const db=new DatabaseSync('file:'+source+'?immutable=1',{readOnly:true})
 const row=db.prepare('select rec,digest from runs where id=?').get(id)
 db.close()
 assert.equal(createHash('sha256').update(row.rec).digest('hex'),row.digest)
 assert.equal(row.digest,'7ecb53f28220de57e5c2a9f5d116cfb3a6cb98c543de92ab71e72da4c75d03d1')
 const r=JSON.parse(row.rec)
 assert.equal(r.version,'dbcfd135418b3d24a80cc86698380327a854c2ce617894fc6d2d491340181db4')
 assert.deepEqual([r.n,r.m,r.total,r.done,r.generated,r.tests,r.open,r.status],[10,10,425,20,96,981559000,0,'paused'])
 assert(require('../engine/plan.cjs').lazyDense(10,10))
 check(r)
 const changes=[]
 for(const t of r.tasks){
   assert.equal(t.parts.length,1)
   const p=t.parts[0]
   assert.equal(p.until,null)
   d.enumerate(t.index,1,root=>assert.deepEqual(root,t.edges))
   if(p.cursor){
     const old=p.cursor
     p.cursor=d.rewind67(t.edges,old)
     assert(p.cursor.path.length<=old.path.length)
     // Do not increase credit for partial work. Position is a display hint.
     p.lo=0
     changes.push({root:t.index+1,before:old.path.length,after:p.cursor.path.length})
   }
 }
 assert.equal(changes.length,10)
 r.import72={source:id,checksum:row.digest,tests:r.tests,elapsed:r.elapsed,closed:r.done,changes}
 r.id=randomUUID();r.lazy72=true;r.legacyTests=r.tests;r.version=version
 r.updatedAt=new Date().toISOString()
 check(r)
 return r
}
async function convert(target){
 assert(!fs.existsSync(target),'Destination already exists')
 const r=read()
 const tmp=fs.mkdtempSync(path.join(require('node:os').tmpdir(),'kap72copy-'))
 try{
   const s=new Store(tmp)
   try{s.save(r)}finally{await s.close()}
   const src=path.join(tmp,'runs.sqlite')
   require('../local_runtime.cjs').checkSnapshot(src)
   fs.mkdirSync(path.dirname(target),{recursive:true})
   fs.copyFileSync(src,target,fs.constants.COPYFILE_EXCL)
   console.log(JSON.stringify({version,id:r.id,closed:r.done,rolledBack:r.import72.changes.length}))
 }finally{fs.rmSync(tmp,{recursive:true,force:true})}
}
if(require.main===module)convert(path.resolve(process.argv[2]||'state/last.sqlite')).catch(e=>{console.error(e);process.exitCode=1})
module.exports={read,convert}

