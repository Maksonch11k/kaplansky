'use strict'
const fs=require('node:fs'),assert=require('node:assert/strict'),path=require('node:path')
const root=path.join(__dirname,'vA')
const {version,Store}=require('./vA/store.cjs')
const hints=require('./hints.cjs')
async function run(){
 const base=fs.mkdtempSync(path.join(__dirname,'tmp','trial-'))
 const store=new Store(base),name=path.basename(base)+'.json'
 const input=items=>{fs.writeFileSync(path.join(__dirname,'inputs',name),JSON.stringify({format:'kap-claims/1',build:version,items}));return hints(root,store,name)}
 const valid=['pair',[0,0,1,0,1,0,1,1,0]]
 const bad=['pair',[0,0,1,0,1,0,1,1,2]]
 const system=['solvable',[2,[[2,2,1,1]]]]
 const count=()=>store.bank.db.prepare('select count(*) as n from facts').get().n
 assert.throws(()=>input([valid,bad]),/Unproved/)
 assert.throws(()=>input([valid,['failed',system[1]]]),/Unproved/)
 assert.equal(count(),0)
 assert.equal(input([valid,system]).added,2)
 assert.equal(input([valid,system]).added,0)
 assert.equal(count(),2)
 await store.close()
 const reopened=new Store(base)
 assert(reopened.rules.has(JSON.stringify(valid[1])))
 await reopened.close()
 console.log('verified, idempotent and persisted')
}
run().catch(e=>{console.error(e);process.exit(1)})
