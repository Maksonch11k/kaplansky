'use strict'
// Time the same ordinal intervals. The fixtures are immutable and contain
// no server state. No prefix, depth cap or artificial cutoff in either solver.
const fs=require('node:fs'),path=require('node:path')
const assert=require('node:assert/strict')
const here=path.resolve(__dirname,'..')
const items=require('./deep-words.json')
if(process.env.LOG)assert(!fs.existsSync(process.env.LOG))
const variants={
 v46:path.resolve(process.argv[2]||path.join(here,'../general_turbo46_release')),
 v5:here
}
const load=dir=>{
 const {native}=require(path.join(dir,'engine/backend.cjs'))
 const {version}=require(path.join(dir,'package.json'))
 assert(native)
 return {native,version,slice:require(path.join(dir,'engine/turbo.cjs')).slice}
}
const old=load(variants.v46),now=load(variants.v5)
assert.match(old.version,/^4\.6\./);assert.match(now.version,/^5\./)
const reps=Number(process.env.REPS||3)
const median=a=>a.slice().sort((x,y)=>x-y)[Math.floor(a.length/2)]
function run(impl,x,from) {
 const {n,m,E,until}=x
 impl.native.reset()
 const t=performance.now()
 const q=impl.slice(n,m,E,from,65536,{local:true,until})
 const dt=performance.now()-t
 assert(q.done&&!q.open&&q.cursor===null&&!q.samples.length,'Incomplete interval '+[n,m,from?.path.length])
 return {ms:dt,stats:q.stats}
}
const warm=items.find(x=>x.n===20)
for(const v of [old,now])run(v,warm,null)
const cases=items.map(x=>[x,null])
for(const x of items)if(x.from)cases.push([x,x.from])
const out=cases.map(([x,from])=>({n:x.n,m:x.m,part:from?'suffix':'root',v46:[],v5:[]}))
for(let rep=0;rep<reps;rep++){
 for(let i=0;i<cases.length;++i){
  const j=rep%2?cases.length-1-i:i,[x,from]=cases[j],z=out[j]
  for(const key of (j+rep)%2?['v5','v46']:['v46','v5']){
    const r=run(key==='v46'?old:now,x,from)
    z[key].push(r.ms)
    z['stats'+key]=r.stats
  }
  z.before=median(z.v46);z.after=median(z.v5)
  console.log(rep,x.n,x.m,z.part,z.before.toFixed(2),z.after.toFixed(2),z.statsv46.tests,z.statsv5.tests,z.statsv5.maxDepth)
  if(process.env.LOG)fs.writeFileSync(process.env.LOG,JSON.stringify({platform:process.platform,node:process.version,reps,out},null,1)+'\n')
 }
}
