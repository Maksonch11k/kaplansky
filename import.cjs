'use strict'
// Explicit, offline conversion of a 4.4, 5.1, 5.2, 5.3, 5.4 or 5.5 backup. The original, including
// the SQLite sidecars, is never opened by SQLite or modified.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {DatabaseSync}=require('node:sqlite')
const {createHash,randomUUID}=require('node:crypto')
const assert=require('node:assert/strict')
const {slice,backend,enumerateRange}=require('./engine/turbo.cjs')
const {counts}=require('./engine/plan.cjs')
const {Store,check,version}=require('./store.cjs')
const v44='34bb018d5f28ddf7bd3cdade1c624bb262d34953e46ca7ab0233a849bc212d57'
const v51='8d3e4f735843f9efd247bc95c7b575a6c8b5ce9d65db27eb468431cd5b37d436'
const v52='829ae26f905f163220162f70195e5c59382fa3e3b16597b829cedda09f82f09f'
const v53='9d9ab17c866adae67b649b2a8271e0c23c0ee18c0daaf24db06d1cc8ae82ffda'
const v54='a7a78e7d35b096d83d7a5977d3bea8af4d4b363c01e49c1dcb7443c1fda8e83e'
const v55='1e04e666d714056fcd4e6196be649daa81a3e9bbd6f90a9fda15f38db07fd1dc'
const sources=new Map([[v44,'4.4'],[v51,'5.1'],[v52,'5.2'],[v53,'5.3'],[v54,'5.4'],[v55,'5.5']])
const sha=data=>createHash('sha256').update(data).digest('hex')

function validate(r){
  assert(backend==='native'&&process.env.KAP_ENUMERATE!=='1','Use the native default build')
  assert(sources.has(r.version),'Expected a verified Turbo 5.5, 5.4, 5.3, 5.2, 5.1 or 4.4 release')
  assert(['running','pausing','paused','stopping','stopped'].includes(r.status))
  check(r)
  const n=Math.min(r.n,r.m),m=Math.max(r.n,r.m)
  assert(n>=3&&n<=8&&m<=512&&n*m<=4096&&n*m%2===0)
  assert(r.open===0&&r.tasks.length>0&&r.reuse.roots===0&&!r.reuse.width&&!r.reuse.divisor)
  const info=counts(n,m)
  assert.equal(String(r.total),info.chosen)
  assert.equal(String(r.ordered),info.ordered)
  assert(Number.isSafeInteger(r.total)&&r.total>0)
  assert(r.generated<=r.total&&r.done+r.tasks.length===r.generated)
  if(r.version!==v52&&r.version!==v53&&r.version!==v54&&r.version!==v55)assert.equal(r.total,r.generated)
  // n<=8 uses enumerateRange(..., generated, ...), not a mutable iterator.
  // Never credit future catalogue entries to a completed group.
  assert(Number.isSafeInteger(r.legacyTests??0)&&(r.legacyTests??0)>=0)
  assert.equal(r.after,null)
  const span=r.total<=64?1:Math.ceil(r.total/32)
  assert.equal(r.groups.size,span)
  assert.equal(r.groups.list.length,Math.ceil(r.total/span))
  const pending=new Map()
  for(const t of r.tasks){
    assert(t.parts?.length&&t.open===0)
    assert.equal(enumerateRange(n,m,t.index,1,E=>{assert.deepEqual(E,t.edges)}),1)
    for(const piece of t.parts){
      // A zero length interval verifies the path, its exact checksum
      // and every ordinal in the new native walk, with no DFS work.
      for(const cursor of [piece.cursor,piece.until])if(cursor!=null){
        const z=slice(n,m,t.edges,cursor,1,{until:cursor,local:true})
        assert(z.done&&!z.tests&&!z.open)
      }
    }
    const idx=Math.floor(t.index/span),a=pending.get(idx)||{tasks:0,parts:0}
    a.tasks++;a.parts+=t.parts.length;pending.set(idx,a)
  }
  let tests=0
  for(const [idx,g] of r.groups.list.entries()){
    const a=pending.get(idx)||{tasks:0,parts:0}
    assert.equal(g.count,Math.min(span,r.total-idx*span))
    assert.equal(g.first,idx*span+1)
    assert.equal(g.last,idx*span+g.count)
    const generated=Math.max(0,Math.min(g.count,r.generated-idx*span))
    assert(Number.isSafeInteger(g.extra)&&g.extra>=0)
    assert(Number.isSafeInteger(g.finished)&&g.finished>=g.closed)
    assert.equal(g.closed,generated-a.tasks)
    assert.equal(g.finished+a.parts,generated+g.extra)
    if(!generated)assert(g.tests===0&&g.extra===0)
    assert.equal(g.reused,0)
    assert(Number.isSafeInteger(g.tests)&&g.tests>=0)
    tests+=g.tests
  }
  assert.equal(tests+(r.legacyTests||0),r.tests)
  assert(r.workers>0&&Number.isSafeInteger(r.workers))
  return m
}
function read(file){
  const dir=fs.mkdtempSync(path.join(os.tmpdir(),'kap-read44-'))
  const copy=path.join(dir,'copy.sqlite')
  try{
    fs.copyFileSync(file,copy,fs.constants.COPYFILE_EXCL)
    const db=new DatabaseSync(copy,{readOnly:true})
    try{
      assert.equal(db.prepare('PRAGMA quick_check').get().quick_check,'ok')
      const pending=[]
      for(const {id,rec,digest} of db.prepare('SELECT id,rec,digest FROM runs').iterate()){
        assert.equal(sha(rec),digest,'Bad snapshot checksum')
        const r=JSON.parse(rec)
        assert.equal(r.id,id)
        if(!sources.has(r.version)||['excluded','open'].includes(r.status))continue
        assert.equal(db.prepare('SELECT count(*) AS n FROM candidates WHERE id=?').get(id).n,0)
        pending.push({r,digest})
      }
      assert(pending.length,'No unfinished supported searches in snapshot')
      const memo=db.prepare("SELECT 1 FROM sqlite_master WHERE type='table' AND name='memo'").get()?
        db.prepare('SELECT key,reason,origin,digest FROM memo ORDER BY rowid DESC LIMIT 4096').all():[]
      return {pending,memo}
    }finally{db.close()}
  }finally{
    for(const ext of ['','-wal','-shm','-journal'])if(fs.existsSync(copy+ext))fs.unlinkSync(copy+ext)
    fs.rmdirSync(dir)
  }
}
function prepare({r,digest}){
  const m=validate(r)
  r.imported={label:sources.get(r.version),previous:r.imported,version:r.version,
    sourceId:r.id,digest,at:r.updatedAt,tests:r.tests,done:r.done}
  r.status='paused';r.reason=null;r.id=randomUUID();r.version=version
  r.memoryNote=null
  r.workers=Math.min(r.workers,64,os.availableParallelism())
  r.updatedAt=new Date().toISOString()
  // Do not export inherited partial proofs to any other support width.
  r.fullWidth=m
  for(const t of r.tasks){t.maxFull=m;t.wide=false;t.independent=false}
  check(r)
  return r
}
async function convertAll(source,destination,single=false){
  assert(!fs.existsSync(destination),'Use a new folder. Existing state is never replaced')
  const {pending:rows,memo}=read(source)
  if(single)assert.equal(rows.length,1,'Expected one unfinished supported search')
  const runs=rows.map(prepare)
  assert.equal(new Set(runs.map(r=>[r.n,r.m].sort((a,b)=>a-b).join('x'))).size,runs.length,
    'Duplicate dimensions in snapshot')
  runs.sort((a,b)=>a.imported.at.localeCompare(b.imported.at))
  const parent=path.dirname(destination)
  const scratch=fs.mkdtempSync(path.join(parent,'.kap-import-'))
  try{
    const store=new Store(scratch)
    try{
      const restored=store.restoreMemo(memo)
      for(const r of runs){r.imported.memo=restored;store.save(r)}
      const records=store.load()
      assert.equal(records.size,runs.length)
      for(const r of runs){
        const saved=records.get(r.id)
        assert.equal(saved.status,'paused')
        assert.deepEqual(saved.tasks,r.tasks)
        assert.equal(saved.tests,r.tests)
        assert.equal(saved.generated,r.generated)
      }
    }finally{await store.close()}
    fs.mkdirSync(destination)
    const src=path.join(scratch,'runs.sqlite')
    fs.copyFileSync(src,path.join(destination,'runs.sqlite'),fs.constants.COPYFILE_EXCL)
    fs.copyFileSync(path.join(scratch,'knowledge.sqlite'),path.join(destination,'knowledge.sqlite'),fs.constants.COPYFILE_EXCL)
  }finally{
    for(const name of fs.readdirSync(scratch))fs.unlinkSync(path.join(scratch,name))
    fs.rmdirSync(scratch)
  }
  return runs
}
async function convert(source,destination){
  return (await convertAll(source,destination,true))[0]
}
module.exports={convert,convertAll,validate}
if(require.main===module){
  const [file,dest]=process.argv.slice(2)
  if(!file)throw Error('Usage: node import.cjs path/to/last.sqlite [new-folder]')
  convertAll(path.resolve(file),dest?path.resolve(dest):path.join(__dirname,'state')).then(runs=>{
    console.log('Reverified presentations',runs[0].imported.memo)
    for(const r of runs)console.log('Imported PAUSED',r.n+'x'+r.m,r.done+'/'+r.total,r.tests,r.imported.at)
  }).catch(e=>{console.error(e.message);process.exitCode=1})
}
