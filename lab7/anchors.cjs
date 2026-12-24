'use strict'
const {createHash}=require('node:crypto')
module.exports=[[26,"642-1135",0.3055624678149132,[2,6,0,0,0,3,3,2,4,15,11,0,8,39,3,1,12,23,24,4,5,36,36,27]],[27,"642-1144",0.4356925838747138,[3,7,2,4,1,3,3,2,5,22,6,3,7,2,0,15,21,29,42,22,37]]].map(([id,key,_,path])=>{
  const seed=[]
  let p=0
  for(const z of key.split('-')[1]){
    for(let j=1;j<Number(z);j++)seed.push([0,1,p+j-1,p+j])
    p+=Number(z)
  }
  const digest='055f73399dda13a2e45044a1868e17a00eac83e2a50f853c3d233fcc7a0a34ee'
  const hash=createHash('sha256').update(JSON.stringify(['dense67',digest,0,key,seed,path])).digest('hex')
  return {id,root:{dense67:id-1,key},start:{v:67,path,hash}}
})
