'use strict'
// A short live test. The state belongs to this process alone.
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {createApp}=require('../server.cjs')
async function test(){
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'kap-large-test-'))
 let app
 try{
  for(const [n,m] of [[30,30],[64,64],[100,100]]){
   let id,tests=0
   for(let round=0;round<2;round++){
    app=await createApp({port:0,folder:dir,ms:100})
    const root='http://127.0.0.1:'+app.port+'/api/'
    const state=async()=>await (await fetch(root+'state')).json()
    const {token,backend}=await state()
    assert.equal(backend,'native')
    const post=async(op,body)=>{
      const r=await fetch(root+op,{method:'POST',headers:{'content-type':'application/json','x-run-token':token},body:JSON.stringify(body)})
      const result=await r.json()
      if(!r.ok)throw Error(JSON.stringify(result))
      return result
    }
    const until=async f=>{
      const end=Date.now()+45000
      do{
        await new Promise(resolve=>setTimeout(resolve,70))
        const x=await state()
        if(x.run?.status==='error')throw Error(x.run.reason)
        if(f(x.run))return x.run
        if(x.run?.status==='paused')throw Error(x.run.reason||'Unexpected pause')
      }while(Date.now()<end)
      throw Error('Timed out waiting for the test job')
    }
    if(!round)id=(await post('start',{n,m,workers:1})).run.id
    else{
      const s=await state()
      assert.equal(s.run.id,id);assert.equal(s.run.tests,tests)
      await post('resume',{id,workers:1})
    }
    await until(r=>r.status==='running'&&r.tests>tests+4096)
    await post('pause',{id})
    const r=await until(r=>r.status==='paused')
    assert(r.tests>tests);tests=r.tests
    console.log(n+'x'+m,backend,round?'resumed':'fresh',r.status,r.tests,'open',r.open,'roots',r.total)
    await app.close();app=null
   }
  }
 }finally{
   if(app)await app.close()
   // Only the files of the unique temporary test directory.
   for(const name of fs.readdirSync(dir))if(fs.statSync(path.join(dir,name)).isFile())fs.unlinkSync(path.join(dir,name))
   fs.rmdirSync(dir)
 }
}
test().catch(error=>{console.error(error);process.exitCode=1})
