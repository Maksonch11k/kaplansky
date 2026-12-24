'use strict'
// A proof found after changing coordinates is a proof for the input.
// No cache or host policy can turn an undecided test into a rejection.
const {groupTest}=require('./backend.cjs')
function retry(n,m,F,js=false) {
  if(n*m>400||F.length*2!==n*m)return null
  const buffer=new Int32Array(4*F.length)
  const E=F.map(()=>[0,0,0,0])
  const stats={collision:0,failed:0,solvable:0,memoHits:0}
  const limits=Math.min(n*m,64)
  for(const transpose of [true,false]){
    const a=transpose?m:n, b=transpose?n:m
    const test=groupTest(a,E,buffer,stats,{js})
    for(let k=0;k<limits;k++){
      const i=k%b,j=Math.floor(k/b)
      for(let r=0;r<F.length;r++){
        const s=(k+r)%F.length
        const src=F[k&1?s:F.length-1-s],e=E[r]
        e[0]=(src[transpose?2:0]+i)%b
        e[1]=(src[transpose?3:1]+i)%b
        e[2]=(src[transpose?0:2]+j)%a
        e[3]=(src[transpose?1:3]+j)%a
        buffer.set(e,4*r)
      }
      if(test(b)){
        const reason=stats.collision?'collision':stats.solvable?'solvable':'failed'
        return {transpose,k,reason}
      }
    }
  }
  return null
}
module.exports={retry}
