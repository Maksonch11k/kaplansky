'use strict'
const {createHash}=require('node:crypto')
const {native}=require('../engine/backend.cjs')
const {solveRelations}=require('../engine/index.cjs')
const sha=s=>createHash('sha256').update(s).digest('hex')
const digest=(key,reason,origin)=>sha(JSON.stringify([key,reason,origin]))
function system(key){
  if(typeof key!=='string'||key.length>2048)return
  try{
    const [rank,R]=JSON.parse(key)
    if(!Number.isInteger(rank)||rank<2||rank>128||!Array.isArray(R)||!R.length||
       JSON.stringify([rank,R])!==key)return
    for(const w of R){
      if(!Array.isArray(w)||!w.length)return
      for(let j=0;j<w.length;j++){
        const x=w[j]
        if(!Number.isInteger(x)||!x||Math.abs(x)>rank||x===-w[(j+1)%w.length])return
      }
    }
    return [rank,R]
  }catch{}
}
function prove(rank,R,expected){
  if(native?.certificate){
    const data=[rank,R.length]
    for(const w of R)data.push(w.length,...w)
    const result=(native.reprove||native.certificate)(Int32Array.from(data))
    const answer=result===2?'solvable':result===4?'failed':null
    if(answer)return answer
  }
  try{return solveRelations(rank,R)}catch{return null}
}
function verify(key,reason,origin,checksum){
  if(typeof origin!=='string'||origin.length>64||!['failed','solvable'].includes(reason)||
     digest(key,reason,origin)!==checksum)return false
  const t=system(key)
  return !!t&&prove(...t,reason)===reason
}
function rule(row){
  if(!Array.isArray(row)||row.length<9||row.length>73||row.length%4!==1||
     !row.every(x=>Number.isInteger(x)&&x>=0&&x<=36))return false
  return native?.rule?.(Int32Array.from(row),0)===1
}
module.exports={sha,digest,system,prove,verify,rule}
