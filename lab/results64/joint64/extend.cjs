'use strict'
// Resume the censored 6.2.1 baseline without importing any learned rules.
// Every block owns a disjoint arithmetic progression through the input.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const [root,stem,previous,seconds,slot='0',stride='1']=process.argv.slice(2)
assert.equal(require(root+'/package.json').version,'6.2.1')
const {native}=require(root+'/engine/backend.cjs'),solver=require(root+'/engine/turbo.cjs')
const attach=require(root+'/transfer/archive.cjs').attach
const lines=fs.readFileSync(path.join(__dirname,stem+'.in'),'utf8').trim().split('\n')
const read=()=>fs.readFileSync(previous,'utf8').split('\n').slice(0,-1).map(l=>JSON.parse(l))
const wait=new Int32Array(new SharedArrayBuffer(4))
assert(Number.isSafeInteger(+slot)&&Number.isSafeInteger(+stride)&&+slot<+stride&&+slot>=0&&+seconds>0)
for(let t=+slot;t<lines.length;t+=+stride){
 let retries=0,all=read()
 while(!all[t]&&++retries<360){Atomics.wait(wait,0,0,1000);all=read()}
 const before=all[t],[n,m,i,d,...edges]=lines[t].split(/\s+/).map(Number)
 assert(before&&before.n===n&&before.m===m&&before.i===i&&before.total>0&&before.cpu>0)
 assert.equal(before.done,before.cursor===null)
 let E
 solver.enumerateRange(n,m,i,1,q=>E=q)
 assert(E&&E.length===d)
 assert.deepEqual(E.flat(),edges)
 native.reset();assert.equal(attach(native),383271)
 let {cpu,total,cursor}=before
 if(cursor){
  const z=solver.slice(n,m,E,cursor,16384,{local:true,until:cursor})
  assert(z.done&&!z.cursor&&!z.open&&!z.tests)
  const start=process.cpuUsage()
  do{
   const result=solver.slice(n,m,E,cursor,16384,{local:true})
   assert(!result.open&&!result.samples.length&&result.done===!result.cursor&&result.tests>0)
   cursor=result.cursor;total+=result.tests
   const u=process.cpuUsage(start)
   cpu=before.cpu+(u.system+u.user)/1e6
  }while(cursor&&cpu<+seconds)
 }
 console.log(JSON.stringify({n,m,i,total,cpu,done:!cursor,cursor,before}))
}
