'use strict'
// Standalone proof of one catalogue star. No queue, database or v4 cursor.
const {spawnSync}=require('node:child_process')
const {enumerateRange}=require('../engine/turbo.cjs')
const {executable}=require('./build.cjs')
const DEFAULT_LIMIT=30000000
const supported=(n,m)=>n===5&&m===14||n===6&&m===12||n===7&&m===10||n===8&&m===8
const count=x=>Number.isSafeInteger(x)&&x>=0
const validLimit=x=>count(x)&&x>=1&&x<=2147483647
function star(n,m,i){
  if(!supported(n,m)||!count(i))throw RangeError('Invalid joint search input')
  let edges
  const seen=enumerateRange(n,m,i,1,E=>{edges=E.flat()})
  return seen===1?edges:null
}
function validate(r,n,m,i,edges,limit,status){
  if(!supported(n,m)||!count(i)||!validLimit(limit)||r?.n!==n||r.m!==m||r.i!==i||
     !Array.isArray(edges)||edges.length!==4*n||!Array.isArray(r.edges)||r.edges.length!==edges.length||
     !edges.every((x,j)=>r.edges[j]===x)||!count(r.nodes)||r.nodes>limit||!count(r.probes)||
     !count(r.open)||r.open>r.nodes||!Number.isFinite(r.cpu)||r.cpu<0)return false
  if(status===0)return r.excluded===true&&r.reason==='closed'&&r.nodes>0&&r.open===0
  return status===1&&r.excluded===false&&
    ['rank','classification','relations','markers','basis','budget','open','word_limit'].includes(r.reason)&&
    (r.open>0)===(r.reason==='open')
}
function search(n,m,i,limit=DEFAULT_LIMIT){
  if(!validLimit(limit))throw RangeError('Invalid joint search limit')
  const before=performance.now()
  const elapsed=()=>(performance.now()-before)/1000
  const unknown=reason=>({n,m,i,status:'unknown',excluded:false,reason,limit,elapsed:elapsed()})
  const edges=star(n,m,i)
  if(!edges)return unknown('outside_catalogue')
  const leaves=Math.max(...edges.filter((_,k)=>k%4===1))
  if(leaves!==3&&!(leaves===2&&(n===5||n===6)))return unknown('geometry')
  const z=spawnSync(executable,[String(limit)],{
    input:[n,m,i,n,...edges].join(' ')+'\n',encoding:'utf8',windowsHide:true,maxBuffer:16384
  })
  if(z.error||z.signal)return unknown(z.error?.code==='ENOENT'?'run node joint64/build.cjs':z.error?.message||z.signal)
  let r
  try{r=JSON.parse(z.stdout)}catch{return unknown('invalid solver output')}
  if(!validate(r,n,m,i,edges,limit,z.status))return unknown('inconsistent solver output')
  return {...r,status:r.excluded?'excluded':'unknown',limit,elapsed:elapsed()}
}
function parse(args){
  let limit=DEFAULT_LIMIT
  if(args.at(-2)==='--limit'){
    if(!/^\d+$/.test(args.at(-1)))return null
    limit=Number(args.at(-1));args=args.slice(0,-2)
  }
  if(args.length<3||args.some(a=>!/^\d+$/.test(a))||!validLimit(limit))return null
  const [n,m,...indices]=args.map(Number)
  return supported(n,m)&&indices.every(count)?{n,m,indices,limit}:null
}
if(require.main===module){
  const job=parse(process.argv.slice(2))
  if(!job){
    console.error('node joint64/run.cjs n m index [index ...] [--limit N]\n5 × 14, 6 × 12, 7 × 10 or 8 × 8, zero-based indices, 1 ≤ N ≤ 2147483647')
    process.exitCode=2
  }else for(const i of job.indices){
    const r=search(job.n,job.m,i,job.limit)
    console.log(JSON.stringify(r))
    if(r.status!=='excluded')process.exitCode=1
  }
}
module.exports={search,parse,star,validate,DEFAULT_LIMIT}
