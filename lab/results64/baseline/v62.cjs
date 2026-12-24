'use strict'
const dir=process.env.V62||'/tmp/k64-piv/four/v62'
const {generate,slice}=require(dir+'/engine/turbo.cjs')
const {native}=require(dir+'/engine/backend.cjs')
if(!native?.walk||require(dir+'/package.json').version!=='6.2.1')throw Error('Use 6.2.1')
native.reset()
const archive=require(dir+'/transfer/archive.cjs').attach(native)
const m=Number(process.argv[2]||22),n=3
let tested=0,open=0,calls=0,starts=0
let t=process.cpuUsage()
generate(n,m,E=>{
  let cursor=null;starts++
  do{
    const z=slice(n,m,E,cursor,65536,{local:true})
    if(z.done===Boolean(z.cursor))throw Error('cursor')
    cursor=z.cursor;calls++;tested+=z.tests;open+=z.open
    if(calls%40===0){
      const h=process.cpuUsage(t)
      console.error(JSON.stringify({n,m,tested,calls,seconds:(h.user+h.system)/1e6}))
    }
  }while(cursor)
})
const cpu=process.cpuUsage(t)
console.log(JSON.stringify({n,m,tested,open,starts,calls,archive,seconds:(cpu.user+cpu.system)/1e6}))
