'use strict'
// End the interval on the first sibling outside the chosen core.
// Validate every candidate boundary by replay, never by floating point.
const {createHash}=require('node:crypto'),d=require('../engine/dense67.cjs')
const points=require('./points.json'),assert=require('node:assert/strict')
const digest='055f73399dda13a2e45044a1868e17a00eac83e2a50f853c3d233fcc7a0a34ee'
function next(root,cursor){
 const seed=[]
 let p=0
 for(const x of root.key.split('-')[1]){
   for(let j=1;j<Number(x);j++)seed.push([0,1,p+j-1,p+j])
   p+=Number(x)
 }
 for(let n=cursor.path.length;n>0;n--){
   const path=cursor.path.slice(0,n)
   ++path[n-1]
   const hash=createHash('sha256').update(JSON.stringify(['dense'+cursor.v,digest,0,root.key,seed,path])).digest('hex')
   const u={v:cursor.v,path,hash}
   try{d.slice(root,u,1,{until:u,deferred:u.v===72});return u}
   catch(e){if(!/invalid dense ordinal/.test(e.message))throw e}
 }
 throw Error('No sibling boundary')
}
function measure(point,limit,opt){
 const {root,start}=point
 const cursor=d.rewind67(root,start),until=next(root,cursor)
 const t=performance.now()
 const x=d.slice(root,cursor,limit,{...opt,parallel:true,until,deferred:true})
 assert(!x.open)
 return {id:root.dense67+1,name:root.key,from:cursor.path.length,to:until.path.length,done:x.done,ms:+(performance.now()-t).toFixed(2),...x.stats}
}
if(require.main===module){
 for(const p of points){
   if(process.argv[3]&&!process.argv[3].split(',').includes(String(p.root.dense67+1)))continue
   for(const free of [false,true])console.log(JSON.stringify({free,...measure(p,+(process.argv[2]||120000),{free})}))
 }
}
module.exports={points,measure,next}

