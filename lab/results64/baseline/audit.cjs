'use strict'
// Check all stored runs. Optionally reconstruct every checkpoint on v6.2.1.
const {readFileSync,readdirSync,existsSync}=require('node:fs')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const path=require('node:path')
const root=process.env.V62&&path.resolve(process.env.V62)
const read=f=>readFileSync(path.join(__dirname,f),'utf8').trim()
const load=f=>JSON.parse(read(f))
let turbo
if(root){
  assert.equal(require(root+'/package.json').version,'6.2.1')
  const {native}=require(root+'/engine/backend.cjs')
  native.reset()
  assert.equal(require(root+'/transfer/archive.cjs').attach(native),383271)
  turbo=require(root+'/engine/turbo.cjs')
}
function old4(m){
  const roots=[]
  if(turbo)turbo.generate(4,m,E=>roots.push(structuredClone(E)))
  if(turbo)assert.equal(roots.length,28)
  let prev={calls:0,tested:0,completed:0,seconds:0,done:false},records=0
  const files=readdirSync(__dirname).filter(s=>s.startsWith(m+'-')&&s.endsWith('.steps'))
  assert(files.length>=(m===15?3:2))
  for(let i=1;i<=files.length;i++){
    const name=m+'-'+i
    assert(!prev.done)
    for(const s of read(name+'.steps').split('\n').map(l=>JSON.parse(l))){
      assert.equal(s.n,4);assert.equal(s.m,m)
      assert(s.archive===383271&&s.total===28&&!s.done&&s.open===0)
      const gap=s.calls-prev.calls
      assert(gap>=1&&gap<=8&&s.seconds>=prev.seconds)
      assert([0,1].includes(s.completed-prev.completed)&&s.completed<=28)
      assert(s.tested>=prev.tested&&s.tested-prev.tested<=65536*gap)
      prev=s;records++
    }
    const {s,cursor,E}=load(name+'.checkpoint')
    assert.deepEqual(prev,s)
    if(turbo)assert.deepEqual(E,roots[s.completed-(cursor?0:1)])
    if(cursor){
      assert.equal(cursor.v,4)
      assert.equal(cursor.hash,createHash('sha256').update(JSON.stringify(['turbo4',4,m,E,true,cursor.path])).digest('hex'))
      if(turbo){
        const r=turbo.slice(4,m,E,cursor,1,{local:true,until:cursor})
        assert(r.done&&r.tests===0&&r.open===0)
      }
    }
    const z=load(name+'.json')
    assert.deepEqual({...z,done:false,seconds:prev.seconds},prev)
    assert(z.seconds>=s.seconds)
    if(z.done)assert(z.completed===28&&!cursor)
    else assert.deepEqual(z,s)
    prev=z
  }
  return {...prev,records}
}
const sums=[]
for(const [n,m] of [[3,22],[3,24],[3,26],[3,28],[4,14],[4,15]]){
  const a=n===4?old4(m):load('pair-'+m+'.json')
  assert(a.n===n&&a.m===m&&a.archive===383271&&a.open===0&&a.seconds>0)
  if(n===3)assert.equal(a.starts,4)
  const check=(name,expected)=>{
    const files=readdirSync(path.join(__dirname,'..',name)).filter(f=>f.endsWith('-'+n+'-'+m+'.json'))
    const runs=files.map(f=>load('../'+name+'/'+f))
    assert(runs.length>=3)
    for(const z of runs){
      assert(z.status==='excluded'&&z.n===n&&z.m===m&&z.open===0&&z.paused===false)
      assert.equal(z.closed,expected)
      assert.equal(z.closed,z.templates)
      assert(z.seconds>0&&!z.workers)
      assert.equal(z.checks,runs[0].checks)
      assert.equal(z.pairs,runs[0].pairs)
    }
    const times=runs.map(r=>r.seconds).sort((a,b)=>a-b)
    const median=(times[Math.floor((times.length-1)/2)]+times[Math.floor(times.length/2)])/2
    return {times,median,checks:runs[0].checks,speed:a.seconds/median,slowest:a.seconds/times.at(-1),fastest:a.seconds/times[0]}
  }
  const earlier=check('cycles',n===4?6:4)
  const final=n===3?check('sequence',m===22?3:4):earlier
  sums.push({n,m,base:a.seconds,done:n===3||a.done,starts:a.completed||a.starts,records:a.records,
    ...(n===3?{earlier}:{}),...final})
}
console.log(JSON.stringify({restored:!!turbo,sums},null,2))
