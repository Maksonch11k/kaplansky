'use strict'
// Inspect a saved native 10x10 run and optionally back up a PAUSED run.
// Only open source databases read-only. Keep the queue separate from facts.
const {DatabaseSync,backup}=require('node:sqlite')
const path=require('node:path')
const fs=require('node:fs')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const t=require('../engine/turbo.cjs')
const {version}=require('../store.cjs')
const {checkTask}=require('../parts.cjs')
const sha=x=>createHash('sha256').update(x).digest('hex')
const open=(folder,name)=>{
  const db=new DatabaseSync(path.join(folder,name),{readOnly:true})
  db.exec('PRAGMA busy_timeout=5000;PRAGMA query_only=ON')
  return db
}
function inspect(folder,id){
  const db=open(folder,'runs.sqlite')
  try{
    const row=db.prepare('SELECT rec,digest FROM runs WHERE id=?').get(id)
    assert(row&&sha(row.rec)===row.digest,'Invalid checksum')
    const r=JSON.parse(row.rec)
    assert(r.id===id&&r.dense67&&r.n===10&&r.m===10&&r.total===425)
    assert(r.version===version||require('../package.json').compatibleCheckpoints[version]?.includes(r.version))
    assert.equal(r.tasks.length+r.done,r.generated)
    assert.equal(db.prepare('SELECT count(*) AS n FROM candidates WHERE id=?').get(id).n,r.open)
    let pieces=0,marks=0
    for(const task of r.tasks){
      checkTask(task)
      assert.equal(task.index,task.edges.dense67)
      const rows=[]
      t.enumerateRange(10,10,task.index,1,e=>{rows.push(e)})
      assert.deepEqual(rows,[task.edges])
      for(const part of task.parts){
        ++pieces
        for(const cursor of [part.cursor,part.until])if(cursor){
          const x=t.slice(10,10,task.edges,cursor,1,{until:cursor})
          assert(x.done&&x.tests===0)
          ++marks
        }
      }
    }
    return {id,status:r.status,version:r.version,tests:r.tests,done:r.done,generated:r.generated,
      workers:r.workers,open:r.open,pieces,marks,queue:sha(JSON.stringify(r.tasks))}
  }finally{db.close()}
}
async function run(){
  const [folder,id,dest]=process.argv.slice(2)
  assert(folder&&id,'Usage: node lab67/checkpoint.cjs FOLDER ID [NEW_BACKUP_FOLDER]')
  const record=inspect(folder,id)
  if(dest){
    assert.equal(record.status,'paused')
    fs.mkdirSync(dest)
    const files={}
    for(const name of ['runs.sqlite','knowledge.sqlite']){
      const file=path.join(dest,name)
      const source=open(folder,name)
      try{await backup(source,file)}finally{source.close()}
      const copy=open(dest,name)
      try{assert.equal(copy.prepare('PRAGMA quick_check').get().quick_check,'ok')}
      finally{copy.close()}
      const h=createHash('sha256')
      for await(const buf of fs.createReadStream(file))h.update(buf)
      files[name]=h.digest('hex')
    }
    assert.deepEqual(inspect(dest,id),record)
    assert.deepEqual(inspect(folder,id),record)
    fs.writeFileSync(path.join(dest,'snapshot.json'),JSON.stringify({...record,files},null,2)+'\n',{flag:'wx'})
  }
  console.log(JSON.stringify(record))
}
run().catch(e=>{console.error(e);process.exitCode=1})
