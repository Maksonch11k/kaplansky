'use strict'
// Time two configurations on the same ordinal intervals. The old
// binary cannot traverse more than 4096 cells. Label ablations separately.
const path=require('node:path'),fs=require('node:fs'),assert=require('node:assert/strict')
const load=(root,opt={})=>{
  const {native}=require(path.join(root,'engine/backend.cjs'))
  assert(native)
  return {native,slice:require(path.join(root,'engine/turbo.cjs')).slice,
          version:require(path.join(root,'package.json')).version,opt}
}
const home=path.resolve(__dirname,'..')
const current=load(home)
const legacy=process.argv.includes('--wide')?null:load(path.resolve(process.env.V46||path.join(home,'../general_turbo46_release')))
const off=load(home,{adaptive:false,privateLeaves:false,stream:false,star:false,charts:false,normal:false,polynomial:false})
if(legacy)assert.match(legacy.version,/^4\.6\./)
assert.match(current.version,/^5\./)
function make(n,m,shape){
 const E=[[0,1,0,1],[0,2,1,0]]
 for(let p=2;p<n;p++){
   const j=shape==='path'?(p===n-1?3:p+1):(p===2?1:p)
   const q=shape==='path'?(p===2?0:p-1):+(shape==='two'&&p>n/2)
   E.push([0,j,p,q])
 }
 return {n,m,shape,E}
}
const cases=[]
const long=process.argv.includes('--long')
if(legacy&&!long)cases.push(...require('./fronts.json'),...require('./additional.json'))
if(long)cases.push(...require('./long.json').filter(x=>legacy||x.n*x.m>4096))
const dimensions=long?[]:[[72,80],[80,96],[100,100],[100,128],[128,128]]
for(const [n,m] of dimensions){
 if(!legacy&&n*m<=4096)continue
 for(const shape of ['fan','path','two']){
  const a=make(n,m,shape)
  const {E}=a
  const control=n*m<=4096?legacy:off
  control.native.reset()
  const z=control.slice(n,m,E,null,1024,{local:true,...control.opt})
  assert(!z.open&&z.cursor)
  cases.push({...a,until:z.cursor})
 }
}
function run(v,{n,m,E,until}){
  v.native.reset()
  const t=performance.now()
  const a=v.slice(n,m,E,null,65536,{local:true,...v.opt,until})
  const ms=performance.now()-t
  assert(a.done&&!a.open&&!a.samples.length&&!a.cursor,'Incomplete interval '+[n,m,a.tests])
  return {ms,tests:a.tests,stats:a.stats}
}
const reps=Number(process.env.REPS||3)
const out=cases.map(({n,m,shape,until})=>({n,m,shape,until,base:n*m>4096?'5-off':'46',before:[],after:[]}))
const log=process.env.LOG||'large-results.json'
assert(!fs.existsSync(log))
for(const v of [current,legacy||off])run(v,cases[0])
for(let r=0;r<reps;r++){
 for(let i=0;i<cases.length;i++){
    const j=r%2?cases.length-1-i:i,x=cases[j],z=out[j]
    const before=z.base==='46'?legacy:off
    for(const k of (j+r)%2?['before','after']:['after','before']){
      z[k].push(run(k==='before'?before:current,x))
    }
    if(!r)console.log(x.n,x.m,x.shape,z.base,(z.before[0].ms/z.after[0].ms).toFixed(2),z.before[0].tests,z.after[0].tests)
 }
 console.log('Round',r+1)
 fs.writeFileSync(log,JSON.stringify({platform:process.platform,node:process.version,out})+'\n')
}
