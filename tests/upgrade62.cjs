'use strict'
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const {upgrade}=require('../transfer/inherit.cjs')
const {owner}=require('../local_runtime.cjs')
const {Store,version,compatible}=require('../store.cjs')
const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-upgrade-'))
const prev=path.join(tmp,'prior'),dest=path.join(tmp,'state')
// The two 6.5 forms use different start representatives from 6.6.
const previous=['1f34ee0b21e9a06ac8ea20d8854809721e42a43bc25d79012b8811521e536ec5',
                'd6473d24fac0076734acce7a30ab52d0b7a9148217592aa07e48c45073f9eb9e']
async function test(){
  let store,lock
  try{
    store=new Store(prev)
    const r={id:'demo',status:'paused',n:5,m:12,tests:123,done:0,open:0,generated:0,total:null,tasks:[]}
    function write(v){
      const s=JSON.stringify({...r,version:v})
      store.put.run(r.id,s,createHash('sha256').update(s).digest('hex'))
    }
    for(const v of previous)assert(!compatible(v))
    assert(compatible(version))
    write(previous[0])
    await store.close();store=null
    lock=owner(prev)
    await assert.rejects(upgrade(prev,dest),/Turbo61/)
    lock.close();lock=null
    assert(!fs.existsSync(dest))
    await assert.rejects(upgrade(prev,dest),/KAP_ENUMERATE/)
    assert(!fs.existsSync(dest))
    store=new Store(prev)
    write(version)
    store.db.prepare('UPDATE runs SET digest=?').run('tampered')
    await store.close();store=null
    await assert.rejects(upgrade(prev,dest),/Invalid run checksum/)
    assert(!fs.existsSync(dest))
    store=new Store(prev)
    write(version)
    store.bank.apply('test',[],[],[],false,['a','b','a'])
    await store.close();store=null
    assert(await upgrade(prev,dest))
    assert(!await upgrade(prev,dest))
    store=new Store(dest)
    assert.deepEqual(store.load().get(r.id),{...r,version})
    assert.equal(store.bank.pendingCount,2)
    assert.equal(store.bank.db.prepare('select count(*) as n from reduce_pending').get().n,2)
    console.log('Upgrade: source lock, traverse mode, known releases, queue, knowledge and duplicate protection OK')
  }finally{
    lock?.close();await store?.close()
    for(const d of [dest,prev])if(fs.existsSync(d)){
      for(const name of fs.readdirSync(d))fs.unlinkSync(path.join(d,name))
      fs.rmdirSync(d)
    }
    fs.rmdirSync(tmp)
  }
}
test().catch(e=>{console.error(e);process.exitCode=1})
