'use strict'
process.env.KAP_TREE7='1' // Exercise the archived matrix traversal.
const assert=require('node:assert/strict')
const {execFileSync}=require('node:child_process')
const path=require('node:path')
const turbo=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
const h=require('../engine/hierarchy7.cjs')
const p=require('../engine/profile7.cjs')
const {verify}=require('../engine/proof7.cjs')
assert.equal(native?.hierarchy7,1)
execFileSync(process.execPath,[path.join(__dirname,'coverage.cjs')],{stdio:'inherit',windowsHide:true})
require('./shifts.cjs')
require('./links.cjs')
execFileSync(process.execPath,[path.join(__dirname,'progress.cjs')],{stdio:'inherit',windowsHide:true})
const first=(n,m,k=0)=>{let r;h.enumerate(n,m,k,1,x=>r=x);return r}
function valid(n,m,E){
  const cells=new Set()
  for(const [a,b,u,v] of E){
    assert(a!==b&&u!==v&&a>=0&&b>=0&&a<m&&b<m&&u>=0&&v>=0&&u<n&&v<n)
    for(const k of [a*n+u,b*n+v]){assert(!cells.has(k));cells.add(k)}
  }
}
for(const [n,m] of [[3,4],[4,5],[6,10],[10,10],[15,20],[16,18],[40,40],[125,514],[1000,1000]]){
  const plan=h.inventory(n,m)
  let lo=plan.lo
  assert.equal(h.enumerate(n,m,0,500,root=>{assert.equal(lo,root.lo);lo=root.hi+1}),Number(plan.chosen))
  assert.equal(lo,plan.hi+1)
  assert.equal(plan.lo,Math.ceil(n*Math.ceil(m/2)*(Math.ceil(m/2)-1)/(2*(m-1))))
}
assert.throws(()=>h.inventory(1001,1000))
assert.throws(()=>h.inventory(15,15))
assert.equal(turbo.inventory(40,40).tree7,true)
assert.equal(turbo.inventory(10,10).chosen,'14')
assert.equal(turbo.inventory(6,10).chosen,'9')
for(const [n,m] of [[3,40],[4,25],[6,10],[10,10],[10,12],[13,16],[15,26],[31,32],[1000,1000]]){
  assert(turbo.inventory(n,m).tree7)
  const roots=[]
  turbo.generate(n,m,x=>{roots.push(x)})
  assert(roots.every((r,i)=>r.tree7===i))
}
const opt=execFileSync(process.execPath,['-e',
  "const t=require('./engine/turbo.cjs');console.log(t.inventory(10,10).tree7)"],{
    cwd:path.join(__dirname,'..'),windowsHide:true,env:{...process.env,KAP_TREE7:'1'}})
assert.equal(String(opt).trim(),'true')
// For many independent multigraphs find an actual densest half by
// exhaustively checking all subsets. No arithmetic bound may lose it.
let seed=17,checked=0
function random(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed}
function verifyTree(size,d){
  const adj=Array.from({length:size},()=>new Int32Array(size))
  const labels=Array.from({length:size},(_,i)=>i)
  const add=(a,b)=>{adj[a][b]++;adj[b][a]++}
  for(let i=0;i<Math.floor(d/2);i++){
    for(let k=size-1;k;k--){const j=random()%(k+1);[labels[k],labels[j]]=[labels[j],labels[k]]}
    for(let j=0;j<size;j++)add(labels[j],labels[(j+1)%size])
  }
  if(d%2)for(let k=0;k<size;k+=2)add(k,k+1)
  const mass=S=>S.reduce((a,i)=>a+S.reduce((b,j)=>b+adj[i][j],0),0)/2
  function go(v,S){
    const e=mass(S)
    assert(e<=p.capacity(S.length,d))
    if(S.length<3)return
    let x=-1,A,B
    for(let mask=1;mask<(1<<S.length);mask++){
      const left=S.filter((_,k)=>mask>>k&1)
      if(left.length!==v.left.size)continue
      const t=mass(left)
      if(t>x){A=left;B=S.filter((_,k)=>!(mask>>k&1));x=t}
    }
    const y=mass(B)
    assert(x>=p.average(S.length,A.length,e))
    p.assign(v,e)
    const range=p.right(v,x,{profileHits:0,blockHits:0,learnedBlocks:0})
    assert(range.lo<=y&&y<=range.hi)
    ++checked;go(v.left,A);go(v.right,B)
  }
  go(p.tree(size,d).root,labels)
}
for(let s=3;s<=11;s++)for(let d=3;d<13;d++)if(!(s*d%2))
  for(let i=0;i<5;i++)verifyTree(s,d)
console.log({checked})
for(const [n,m,k] of [[6,10,0],[10,10,0],[16,18,1],[40,40,0],[1000,1000,0],[1000,1000,63]]){
  const root=first(n,m,k),len=n<16?1200:n<1000?750:8192
  const run=(c,t,opts)=>h.slice(n,m,root,c,t,{parallel:true,...opts})
  let cursor=null,total=0
  for(const t of [1,17,86,len-104]){
    const a=run(cursor,t)
    assert(!a.done&&a.tests===t)
    cursor=a.cursor;total+=t
  }
  const warm=run(null,len-27,{resident:true})
  const again=run(warm.cursor,27,{resident:true})
  assert.equal(again.stats.resumedStack,1)
  assert.equal(warm.stats.tests,len-27)
  assert.deepEqual(again.cursor,cursor)
  const whole=run(null,len)
  assert.equal(total,len);assert.deepEqual(cursor,whole.cursor)
  assert.equal(whole.stats.profileSteps+whole.stats.linkSteps+whole.stats.pairTests,len)
  assert(whole.stats.maxDepth>0)
  assert.equal(run(cursor,100,{until:cursor}).tests,0)
  assert.equal(run(null,2*len,{until:cursor}).tests,len)
  assert.equal(run(cursor,100,{continue:()=>false}).tests,1)
  assert.throws(()=>run({...cursor,path:[0]},10))
  assert.throws(()=>h.slice(n,m,first(n,m,k?0:1),cursor,10))
  valid(n,m,whole.preview)
  const q=whole.treeProfile
  assert.equal(2*q.columnMass+q.columnCut,n*Math.ceil(m/2))
  assert.equal(2*q.rowMass+q.rowCut,m*Math.ceil(n/2))
  assert(q.both<=Math.min(q.rowCut,q.columnCut))
  assert.equal(q.columnLinks.flat().reduce((a,b)=>a+b,0),q.columnCut)
  assert.equal(q.rowLinks.flat().reduce((a,b)=>a+b,0),q.rowCut)
  assert(whole.stats.linkMatrices&&whole.stats.linkSteps>=n+m-4)
  assert.throws(()=>run({...cursor,v:70},10))
  if(n===1000)assert(whole.stats.maxDepth>100&&whole.stats.skippedLabels>0)
  if(whole.cuts.length){
    const cut=whole.cuts[0].cursor
    assert(run(cut,1,{until:cut}).done)
    assert.deepEqual(run(cut,1).cursor?.v,71)
  }
  console.log({n,m,k,steps:whole.tests,pairs:whole.stats.pairTests,depth:whole.stats.maxDepth})
}
// Split a short, completely enumerable tree on all offered boundaries.
{
  const root=first(4,4),run=(cursor,until,budget=100000)=>h.slice(4,4,root,cursor,budget,{until,parallel:true})
  const whole=run(null,null),head=run(null,null,11)
  assert(whole.done&&!whole.open&&head.cuts.length>0)
  let start=head.cursor,count=head.tests
  for(const stop of [...head.cuts.map(x=>x.cursor),null]){
    const x=run(start,stop);assert(x.done);count+=x.tests;start=stop
  }
  assert.equal(count,whole.tests)
}
{
  let rules=0,reuse=0
  const run=()=>h.slice(10,10,first(10,10),null,4096,{learning:true,
    onRule:r=>{assert(verify(r));rules++},onUse:r=>{assert(verify(r));reuse++}})
  // A local conflict need not recur before the end of the first sample.
  const a=run(),b=run()
  assert(rules&&reuse&&a.stats.learnedRules&&b.stats.byRule)
  assert.deepEqual(b.cursor,a.cursor)
  console.log({rules,reuse})
}
for(const {root,start} of require('./anchors.cjs')){
  const run=(cursor,budget,opts)=>turbo.slice(10,10,root,cursor,budget,{local:true,...opts})
  const until=run(start,8192,{propagate:false}).cursor
  const checked=run(start,8192,{until})
  assert(checked.done&&checked.tests<8192&&!checked.open&&checked.stats.bySupport>0)
  // Replaying the prefix with empty support caches may weaken propagation.
  let t=start,total=0
  while(t){
    const r=run(t,512,{until})
    total+=r.tests;t=r.cursor
    assert(!r.open&&total<=8192)
  }
  console.log({key:root.key,checks:checked.tests,sliced:total})
}
execFileSync(process.execPath,[path.join(__dirname,'smoke.cjs')],{
  env:{...process.env,KAP_TEST_SIZE:'10'},stdio:'inherit',windowsHide:true})
console.log('Tree7 OK')
