'use strict'
const dir=process.env.V62||'/tmp/k64-piv/four/v62'
const {generate,slice}=require(dir+'/engine/turbo.cjs')
const {native}=require(dir+'/engine/backend.cjs')
const {writeFileSync,renameSync}=require('node:fs')
if(!native?.walk||require(dir+'/package.json').version!=='6.2.1')throw Error('Use 6.2.1')
native.reset()
const archive=require(dir+'/transfer/archive.cjs').attach(native)
const m=Number(process.argv[2]||14),n=4
const bound=Number(process.argv[3]||1200)
if(m!==14&&m!==15)throw Error('Only support 14 or 15')
const all=[]
generate(n,m,E=>all.push(structuredClone(E)))
let tested=0,open=0,calls=0,completed=0
const saved=JSON.parse(require('node:fs').readFileSync(process.argv[4],'utf8'))
const {s:prev,cursor:from,E:root}=saved
if(prev.n!==n||prev.m!==m||prev.done||prev.total!==all.length||prev.archive!==archive||prev.seconds>=bound) throw Error('mismatched state')
;({tested,open,calls,completed}=prev)
require('node:assert/strict').deepEqual(root,all[completed-(from?0:1)])
const first=completed
let t=process.cpuUsage()
function state(done){
  const u=process.cpuUsage(t)
  return {n,m,tested,calls,completed,total:all.length,archive,open,done,seconds:prev.seconds+(u.user+u.system)/1e6}
}
for(const E of all.slice(first)){
  let cursor=completed===first?from:null
  do{
    const z=slice(n,m,E,cursor,65536,{local:true})
    if(z.done===Boolean(z.cursor))throw Error('cursor')
    cursor=z.cursor;calls++;tested+=z.tests;open+=z.open
    if(!cursor)completed++
    const s=state(false)
    if(calls%8===0||!cursor||s.seconds>=bound){
      console.error(JSON.stringify(s))
      const path='v62four-'+m+'.checkpoint'
      writeFileSync(path+'.new',JSON.stringify({s,cursor,E}))
      renameSync(path+'.new',path)
    }
    if(s.seconds>=bound&&completed!==all.length){
      console.log(JSON.stringify(s));process.exit(0)
    }
  }while(cursor)
}
console.log(JSON.stringify(state(true)))
