'use strict'
// Replay every saved v4 boundary with the reference engine. Opening and
// ending at that boundary must cover the empty interval, at identical E.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const ref=path.resolve(process.argv[2])
assert.equal(require(ref+'/package.json').version,'6.2.1')
const {native}=require(ref+'/engine/backend.cjs'),solver=require(ref+'/engine/turbo.cjs')
const attach=require(ref+'/transfer/archive.cjs').attach
const read=f=>fs.readFileSync(path.resolve(__dirname,f),'utf8').trim().split(/\r?\n/)
const last=[0,1,2,3].flatMap(k=>read('cursor/finish-'+k+'.jsonl').map(s=>JSON.parse(s)))
const by=new Map(last.map(x=>[x.i,x]))
assert(by.size===40)
let checkpoints=0
for(const line of read('5x14.in')){
  const [n,m,i,d,...edges]=line.split(' ').map(Number)
  let E
  solver.enumerateRange(n,m,i,1,q=>E=q)
  assert(E&&E.length===d)
  assert.deepEqual(E.flat(),edges)
  const end=by.get(i)
  assert(end&&end.done&&!end.cursor)
  for(const z of [end.before.before,end.before]){
    assert(z.n===n&&z.m===m&&z.i===i&&z.done===!z.cursor)
    if(z.cursor){
      native.reset()
      assert.equal(attach(native),383271)
      const r=solver.slice(n,m,E,z.cursor,16384,{local:true,until:z.cursor})
      assert(r.done&&!r.cursor&&!r.open&&!r.tests)
      ++checkpoints
    }
  }
}
assert.equal(checkpoints,36)
console.log('5x14 reference checkpoints verified',checkpoints)

