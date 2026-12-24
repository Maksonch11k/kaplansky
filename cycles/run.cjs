'use strict'
// Full graph search. It has no read or write access to the v4 queue.
const {spawnSync}=require('node:child_process')
const {executable}=require('./build.cjs')
const fs=require('node:fs')
function templates(n,m){
  if(n===4&&(m===14||m===15))return 6
  if(n!==3||!Number.isInteger(m)||m<4||m>42||m%2)return 0
  return [3,6,10,14,22,30].filter(x=>x<=m&&!(m===22&&x===22)&&!(x===6&&m<=40)).length
}
function validate(r,n,m,workers){
  const count=templates(n,m)
  if(!count||r?.n!==n||r.m!==m||r.status!=='excluded'||r.paused!==false||r.open!==0||
     r.templates!==count||r.closed!==count||!Number.isSafeInteger(r.checks)||r.checks<=0)return false
  if(workers===1)return r.workers===undefined
  return r.workers===workers&&Array.isArray(r.jobs)&&r.jobs.length===workers&&
     r.jobs.every(j=>Number.isSafeInteger(j)&&j>=0)&&
     r.issued===r.finished&&r.jobs.reduce((a,b)=>a+b,0)===r.issued&&r.peakQueue<=workers*4
}
function search(n,m,workers=1,limit=0,verbose=false){
  if(!Number.isSafeInteger(workers)||workers<1||workers>32||!Number.isSafeInteger(limit)||limit<0||limit&&workers!==1)
    throw new RangeError('1 to 32 workers. Limits are supported for sequential runs only.')
  if(!templates(n,m))return {status:'unknown',reason:'unsupported',n,m}
  if(!fs.existsSync(executable))return {status:'unknown',reason:'run node cycles/build.cjs',n,m}
  const before=performance.now()
  const z=spawnSync(executable,[workers>1?'--parallel':'--full',String(n),String(m),String(workers>1?workers:limit)],
    {stdio:['ignore','pipe',verbose?'inherit':'pipe'],encoding:'utf8',windowsHide:true})
  const elapsed=(performance.now()-before)/1000
  if(z.error||z.signal)return {status:'unknown',n,m,reason:z.error?.message||z.signal}
  let r
  try{r=JSON.parse(z.stdout)}catch{return {status:'unknown',n,m,reason:'invalid solver output'}}
  if(z.status===0&&validate(r,n,m,workers))return {...r,elapsed}
  return {status:'unknown',n,m,reason:r?.reason||(r?.paused?'limit':r?.open?'unresolved':'incomplete'),
    checks:r?.checks,open:r?.open,templates:r?.templates,closed:r?.closed,elapsed}
}
if(require.main===module){
  const argv=process.argv.slice(2)
  if(argv.length<2||argv.length>4||argv.some(x=>!/^\d+$/.test(x))){
    console.error('node cycles/run.cjs n m [workers] [checkLimit]\n3 × 4…42 (even), 4 × 14, 4 × 15')
    process.exitCode=2
  }else{
    const [n,m,w=1,limit=0]=argv.map(Number)
    const result=search(n,m,w,limit,true)
    console.log(JSON.stringify(result))
    if(result.status!=='excluded')process.exitCode=1
  }
}
module.exports={search,templates,validate}
