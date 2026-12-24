'use strict'
// A local, isolated timing harness. No connection to the UI or its database.
// Only the in-memory copy of slice() gets a depth stop. Never write results
// or cursors from this script into the queue.
const fs=require('node:fs'),path=require('node:path')
const assert=require('node:assert/strict')
const {createHash}=require('node:crypto'),{createRequire}=require('node:module')
const home=path.resolve(__dirname,'..')
const dirs={v3:path.resolve(home,'../general_turbo_release'),v41:path.resolve(home,'../general_turbo4_release'),v42:path.resolve(home,"../general_turbo42_release"),v43:path.resolve(home,"../general_turbo43_release"),v44:path.resolve(home,'../general_turbo44_release'),v45:path.resolve(home,'../general_turbo45_release'),v46:path.resolve(process.env.V46||path.join(home,'../general_turbo46_release')),v5:home}
dirs.pilot=path.resolve(process.env.PILOT||path.join(home,'tests/pilot'))
const variants=(process.env.ENGINES||'pilot,v5').split(',')
const opt=v=>v==='pilot'||v==='v3'?{}:{local:true}
for(const v of variants)assert(dirs[v],'Unknown engine '+v)
function load(v,cap){
 const root=dirs[v]||home
 const file=path.join(root,'engine','turbo.cjs'), req=createRequire(file)
 const {native}=req('./backend.cjs')
 assert(native)
 if(!cap)return {solver:req(file),native}
 let text=fs.readFileSync(file,'utf8')
 const token='const next=frame(map,true)'
 assert.equal(text.split(token).length,2)
 text=text.replace(token,'const next=F.length>='+cap+'?{choices:[]}:frame(map,true)')
 if(v!=='v3'){
  assert(text.includes('const limitForBench=0'))
  text=text.replace('const limitForBench=0','const limitForBench='+cap)
 }
 const mod={exports:{}}
 Function('module','require',text)(mod,req)
 return {solver:mod.exports,native}
}
function bench(v,n,m,cap,list,interval){
 const {solver,native}=load(v,cap)
 native.reset()
 const memo=new Map(),unknown=new Map()
 function put(map,key,reason,limit) {
   if(key.length>2048)return
   if(map.size>=limit)map.delete(map.keys().next().value)
   map.set(key,reason)
 }
 let queries=0,saved=0
 const hooks=process.env.NO_HOST?{}:{
   lookup(rank,R){queries++; const k=JSON.stringify([rank,R]);return memo.get(k)||unknown.get(k)},
   record(rank,R,result){if(++saved<=512)put(memo,JSON.stringify([rank,R]),result,24000)},
   onUnknown(rank,R){put(unknown,JSON.stringify([rank,R]),'unknown',12000)}
 }
 Object.assign(hooks,opt(v))
 let bridges=0,reductions=0,coverage=0,blocked=0,proofs=0,probes=0,forced=0,checks=0,lift=0,shifts=0,tests=0,open=0,roots=0,peak=0,alias=0,extra=0,frontier=0,shortcut=0
 if(cap&&v==='v3')hooks.onBranch=(_,d)=>{if(d===cap)frontier++}
 function visit(E){
   roots++
   function mark(p){
     if(!p)return null
     const ver=v==='v3'||v==='pilot'?3:4
     const input=ver===3?['turbo3',n,m,E,p]:['turbo4',n,m,E,true,p]
     return {v:ver,path:p,hash:createHash('sha256').update(JSON.stringify(input)).digest('hex')}
   }
   let cur=mark(interval?.[3])
   hooks.until=mark(interval?.[4])
   do{
    saved=0
    const out=solver.slice(n,m,E,cur,32768,hooks)
    tests+=out.tests;open+=out.open;cur=out.cursor
    if(interval&&tests>500000)throw Error("Long interval "+interval[2])
    bridges+=out.stats.basisBridges||0;reductions+=out.stats.basisReductions||0
    coverage+=out.stats.coverageChecks||0;blocked+=out.stats.byCoverage||0;proofs+=out.stats.relationProofs||0
    probes+=out.stats.residualProbes||0;checks+=out.stats.residualChecks||0;forced+=out.stats.byResidual||0
    lift+=out.stats.byRevisit||0;shifts+=out.stats.byShift||0;alias+=out.stats.byAlias||0;frontier+=out.stats.frontier||0
    extra+=out.stats.byExtra||0;shortcut+=out.stats.shortcut||0
    peak=Math.max(peak,out.stats.maxDepth)
    assert.equal(out.done,cur===null)
   }while(cur)
 }
 const cpu0=process.cpuUsage(),t=performance.now()
 if(list)list.forEach(visit);else solver.generate(n,m,visit)
 const ms=+(performance.now()-t).toFixed(3)
 if(cap){assert.equal(roots,list.length);assert(peak<=cap)}else assert.equal(open,0)
 const c=process.cpuUsage(cpu0)
 return {ms,bridges,reductions,cpu:(c.user+c.system)/1000,tests,roots,...(cap?{frontier,peak}:{open}),alias,extra,shortcut,queries,shifts,lift,probes,checks,forced,coverage,blocked,proofs}
}
function inputs(n,m,cap,count,interval) {
 if(!cap&&!interval)return null
 const solver=load('v5').solver,L=[]
 if(interval)solver.enumerateRange(n,m,interval[2],1,E=>L.push(E))
 else if(n>12){
   const seq=require('../large.cjs').stream(n,m)
   for(let i=0;i<count;i++)L.push(seq.next().value.edges)
 }else{
   const z=Number(solver.inventory(n,m).chosen),k=Math.min(z,count)
   for(let i=0;i<k;i++)solver.enumerateRange(n,m,Math.floor((i+0.5)*z/k),1,E=>L.push(E))
 }
 assert(L.length)
 return L
}
let specs=process.argv.slice(2)
if(!specs.length)specs=['deep','subtrees','3x16','4x9','5x6']
for(const id of variants)for(const [n,m] of [[3,10],[4,6]])bench(id,n,m)
for(let round=0;round<+(process.env.ROUNDS||1);round++)
for(const spec of specs)for(const interval of ['deep','holdout','subtrees','extra'].includes(spec)?require('./'+spec+'.json').flatMap(x=>x.items):spec==='intervals'?require('./intervals.json'):[null]){
 if(interval&&(interval[0]<Number(process.env.MIN_N||0)||interval[0]>Number(process.env.MAX_N||128)))continue
 const [n,m,cap,count]=interval?interval.slice(0,2):spec.split('x').map(Number)
 const list=inputs(n,m,cap,count,interval)
 const row={spec,n,m,round,cap:cap||null,interval:interval?.[2]??null}
 for(let id of round%2?[...variants].reverse():variants)row[id]=bench(id,n,m,cap,list,interval)
 if(process.env.RESULTS)fs.appendFileSync(process.env.RESULTS,JSON.stringify(row)+'\n')
 console.log(spec+(interval?'/'+interval.slice(0,3).join('x'):''),...variants.map(id=>[id,row[id].ms,row[id].tests,row[id].extra,row[id].lift].join(' ')))
}
