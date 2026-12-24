'use strict'
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path')
const {spawnSync}=require('node:child_process')
const {parse,star,validate,DEFAULT_LIMIT}=require('./run.cjs')
const seen=new Set()
for(const file of ['all.in','blind.in']){
  const text=fs.readFileSync(path.join(__dirname,'tests',file),'utf8')
  for(const line of text.trim().split(/\r?\n/)){
    const [n,m,i,d,...edges]=line.split(/\s+/).map(Number)
    const key=[n,m,i].join('/')
    assert(!seen.has(key));seen.add(key)
    assert.equal(d,n)
    assert.deepEqual(star(n,m,i),edges,key)
  }
}
assert.equal(seen.size,20)
for(const arg of ['6 12','7 12 0','6 12 -1','6 12 1.5','6 12 1e2','6 12 9007199254740992',
    '6 12 1 --limit','6 12 1 --limit 0','6 12 1 --limit 2147483648','6 12 1 --limit 2 3',
    '6 12 1 --limit 1 --limit 2'])assert.equal(parse(arg.split(' ')),null,arg)
function run(args,code){
  const z=spawnSync(process.execPath,[path.join(__dirname,'run.cjs'),...args.split(' ')],{encoding:'utf8',windowsHide:true})
  if(z.error)throw z.error
  assert.equal(z.status,code,z.stdout+z.stderr)
  if(code===2){assert.equal(z.stdout,'');return []}
  return z.stdout.trim().split(/\r?\n/).map(x=>JSON.parse(x))
}
run('6 12 1x',2)
const mixed=run('6 12 519 0 9999999 1269',1)
assert.deepEqual(mixed.map(r=>[r.i,r.status,r.reason]),[
  [519,'unknown','rank'],[0,'unknown','classification'],[9999999,'unknown','outside_catalogue'],[1269,'excluded','closed']
])
const limited=run('7 10 9589 --limit 1',1)
assert.equal(limited.length,1)
assert.equal(limited[0].reason,'budget')
assert.equal(limited[0].status,'unknown')
assert.equal(limited[0].excluded,false)
const pair=run('6 12 377',0)[0]
assert.deepEqual([pair.nodes,pair.probes],[12948,4439])
const square=run('8 8 48002',0)[0]
assert.deepEqual([square.nodes,square.probes],[17411,50895])
const narrow=run('5 14 22',0)[0]
assert.deepEqual([narrow.nodes,narrow.probes],[168593,12865])
const ok=run('7 10 9589',0)
assert.equal(ok.length,1)
// A stale binary from before cyclic reduction can still return "closed".
// Check deterministic traversal counts, independently of timing.
assert.deepEqual([mixed[3].nodes,mixed[3].probes],[42332,1143])
assert.deepEqual([ok[0].nodes,ok[0].probes],[20440,7819])
for(const x of [mixed[3],ok[0],narrow,square,pair]){
  const {n,m,i}=x,edges=star(n,m,i)
  const valid=(r,status=0)=>validate(r,n,m,i,edges,DEFAULT_LIMIT,status)
  assert(x.elapsed>=0&&x.limit===DEFAULT_LIMIT&&x.status==='excluded'&&valid(x))
  assert(!valid(x,1)&&!valid(x,null))
  for(const change of [{excluded:1},{excluded:false},{open:1},{i:i+1},{reason:'budget'},{edges:edges.slice(1)},
    {edges:edges.with(3,-1)},{nodes:0},{nodes:DEFAULT_LIMIT+1},{probes:-1},{cpu:Infinity}])
    assert(!valid({...x,...change}))
  console.log(n,m,i,x.nodes,x.probes)
}
console.log('joint64 CLI OK, 20 catalogue entries matched')
