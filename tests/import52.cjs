'use strict'
// Test a copy only, never operate on a live DB. Real workers and Jobs.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const {convertAll,validate}=require('../import.cjs')
const {Store}=require('../store.cjs')
const {Jobs}=require('../jobs.cjs')
const {setTimeout:wait}=require('node:timers/promises')
async function main(){
  const source=process.argv[2]
  assert(source,'Supply a copy of the Turbo 5.2 last.sqlite snapshot')
  const root=fs.mkdtempSync(path.join(os.tmpdir(),'kap-migration-53-'))
  const dest=path.join(root,'state')
  const hash=()=>createHash('sha256').update(fs.readFileSync(source)).digest('hex')
  const before=hash()
  let jobs
  try{
    const converted=await convertAll(source,dest)
    await assert.rejects(convertAll(source,dest),/Existing state/)
    assert.equal(hash(),before)
    jobs=new Jobs(new Store(dest),{ms:70})
    assert.equal(jobs.active,null)
    const advances=new Map()
    for(const run of converted){
      const {id,n,m,done,tests}=run
      assert.equal(jobs.runs.get(id).status,'paused')
      const bad=structuredClone(run)
      bad.version=bad.imported.version
      validate(bad)
      const part=bad.tasks.flatMap(t=>t.parts).find(x=>x.cursor)
      if(part){
        const h=part.cursor.hash
        part.cursor.hash='invalid'
        assert.throws(()=>validate(bad),/cursor/i)
        part.cursor.hash=h
      }
      bad.groups.list.at(-1).closed++
      assert.throws(()=>validate(bad))
      const waitFor=async ok=>{
        const until=Date.now()+25000
        do{
          await wait(40)
          const r=jobs.runs.get(id)
          if(r.status==='error')throw Error(r.reason)
          if(ok(r))return r
        }while(Date.now()<until)
        throw Error('Timed out waiting for '+n+'x'+m)
      }
      jobs.command('resume',{id,workers:1})
      const moved=await waitFor(r=>r.tests>tests)
      if(moved.status==='running')jobs.command('pause',{id})
      const end=await waitFor(r=>['paused','excluded'].includes(r.status))
      assert(end.done>=done&&end.open===0&&end.tests>tests)
      advances.set(id,{tests:end.tests,generated:end.generated,status:end.status,tasks:structuredClone(end.tasks)})
      console.log(n+'x'+m,'import / resume / pause',tests,end.tests,'generated',end.generated,'of',end.total)
    }
    await jobs.close()
    jobs=new Jobs(new Store(dest))
    assert.equal(jobs.active,null)
    for(const [id,expected] of advances){
      const {tests,generated,status,tasks}=jobs.runs.get(id)
      assert.deepEqual({tests,generated,status,tasks},expected)
    }
    assert.equal(hash(),before)
    console.log('Reopen and original checksum OK')
  }finally{
    if(jobs)await jobs.close()
    if(fs.existsSync(dest)){
      for(const f of fs.readdirSync(dest))fs.unlinkSync(path.join(dest,f))
      fs.rmdirSync(dest)
    }
    fs.rmdirSync(root)
  }
}
main().catch(e=>{console.error(e);process.exitCode=1})
