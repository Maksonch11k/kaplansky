'use strict'
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const {createApp}=require('../server.cjs')
const {convert,validate}=require('../import.cjs')
const delay=t=>new Promise(r=>setTimeout(r,t))
async function main(){
  const source=process.argv[2]
  assert(source,'Supply a 4.4 or 5.1 backup for the standalone migration test')
  const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-snapshot-test-'))
  const copy=path.join(tmp,'copy.sqlite'),folder=path.join(tmp,'new')
  fs.copyFileSync(source,copy,fs.constants.COPYFILE_EXCL)
  const hash=()=>createHash('sha256').update(fs.readFileSync(copy)).digest('hex')
  const digest=hash()
  let app
  try{
    const r=await convert(copy,folder)
    assert.equal(r.status,'paused')
    await assert.rejects(convert(copy,folder),/Existing state/)
    assert.equal(hash(),digest)
    const bad=structuredClone(r)
    bad.version=r.imported.version
    validate(bad)
    const mark=bad.tasks.flatMap(t=>t.parts).find(p=>p.cursor)?.cursor
    if(mark){mark.hash='wrong';assert.throws(()=>validate(bad),/cursor/)}
    app=await createApp({port:0,folder,ms:50})
    const url='http://127.0.0.1:'+app.port+'/api/'
    const read=async()=>await (await fetch(url+'state')).json()
    const {token,run,activeId}=await read()
    assert(!activeId&&run.status==='paused'&&run.tests===r.tests)
    const command=async op=>{
      const z=await fetch(url+op,{method:'POST',headers:{'content-type':'application/json','x-run-token':token},
        body:JSON.stringify({id:run.id,workers:1})})
      assert.equal(z.status,200)
    }
    const waitFor=async ok=>{
      const until=Date.now()+15000
      do{
        await delay(50)
        const z=await read()
        if(z.run.status==='error')throw Error(z.run.reason)
        if(ok(z))return z.run
      }while(Date.now()<until)
      throw Error('Timed out waiting for the test worker')
    }
    await command('resume')
    await waitFor(z=>z.run.tests>r.tests)
    await command('pause')
    const after=await waitFor(z=>z.run.status==='paused')
    assert(after.done>=r.done&&after.open===0&&after.tests>r.tests)
    await app.close();app=await createApp({port:0,folder})
    const check=await (await fetch('http://127.0.0.1:'+app.port+'/api/state')).json()
    assert.equal(check.run.tests,after.tests)
    assert.equal(check.run.status,'paused')
    assert.equal(hash(),digest)
    console.log('Isolated import, resume, pause, reopen OK',r.done,r.tests,after.tests)
  }finally{
    if(app)await app.close()
    if(fs.existsSync(folder)){
      for(const f of fs.readdirSync(folder))fs.unlinkSync(path.join(folder,f))
      fs.rmdirSync(folder)
    }
    fs.unlinkSync(copy)
    fs.rmdirSync(tmp)
  }
}
main().catch(e=>{console.error(e);process.exitCode=1})
