'use strict'
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {DatabaseSync}=require('node:sqlite')
const {inherit}=require('../transfer/inherit.cjs')
const {Knowledge}=require('../transfer/knowledge.cjs')
const assert=require('node:assert/strict')
const temp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-mini-copy-'))
const dest=path.join(temp,'new')
fs.mkdirSync(dest)
let bank,copy
async function test(){
  const file=path.join(temp,'knowledge.sqlite')
  // An old database whose newest record is still in the WAL.
  const source=new DatabaseSync(file)
  source.exec(`PRAGMA journal_mode=WAL;
    CREATE TABLE facts(id INTEGER PRIMARY KEY,key TEXT UNIQUE,kind INTEGER,reason TEXT,origin TEXT,digest TEXT,
    tag INTEGER,scope INTEGER,us INTEGER,parents TEXT,anchor TEXT,hits INTEGER,cells INTEGER,score INTEGER);
    CREATE TABLE imports(hash TEXT PRIMARY KEY,rows INTEGER);
    CREATE TABLE totals(name TEXT PRIMARY KEY,value INTEGER);
    INSERT INTO totals VALUES('systems',1);
    INSERT INTO facts VALUES(1,'[2,[[1]]]',0,'solvable','5x12','invalid',5,0,1,null,null,0,0,0);`)
  try{
    assert(await inherit(file,dest))
    assert(!await inherit(file,dest))
    copy=new Knowledge(dest)
    assert.equal(copy.info().systems,1)
    assert.equal(copy.db.prepare('select count(*) as n from facts').get().n,1)
    assert.equal(copy.db.prepare('select count(*) as n from live_facts').get().n,1)
    assert.equal(copy.db.prepare("select count(*) as n from sqlite_master where name='runs'").get().n,0)
    assert(!source.prepare('pragma table_info(facts)').all().some(x=>x.name==='covered'))
    let hits=0;copy.warm(()=>hits++);assert.equal(hits,0)
    console.log('Online snapshot, WAL, upgrade isolation, digest check and no overwrite OK')
  }finally{source.close()}
}
test().catch(e=>{console.error(e);process.exitCode=1}).finally(()=>{
  copy?.close()
  for(const dir of [dest,temp]){
    for(const f of fs.readdirSync(dir))fs.unlinkSync(path.join(dir,f))
    fs.rmdirSync(dir)
  }
})
