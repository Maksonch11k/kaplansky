'use strict'

function* plans(L,m){
  const block=[]
  function make(z,v){
    const len=z.length
    if(len>m-3)return
    let msum=len+v.size
    if(L<=3&&msum>2*m-9)return
    if(v.size<=m-6)block.push({z,v:[...v].sort((a,b)=>a-b),hi:z.at(-1)+L})
    for(let i=1;i<L;i++){
      const a=z.at(-1)+i,w=new Set(v)
      for(let j=a;j<a+L;j++)if(w.has(j))w.delete(j);else w.add(j)
      make(z.concat(a),w)
    }
  }
  make([0],new Set(Array.from({length:L},(_,i)=>i)))
  block.sort((a,b)=>b.z.length+b.v.length-a.z.length-a.v.length)
  function* visit(k,w,v,arr){
    if(w===0&&v===0){if(arr.length>=4)yield arr;return}
    if(w<=0||v<=1)return
    for(let j=k;j<block.length;j++){
       const b=block[j]
       if(b.z.length>w||b.v.length>v)continue
       if(b.v.length+b.z.length<w+v&&b.v.length+b.z.length<Math.ceil((w+v)/Math.min(w,v>>1)))break
       yield*visit(j,w-b.z.length,v-b.v.length,arr.concat(b))
    }
  }
  yield* visit(0,m,m,[])
}
module.exports={plans}
if(require.main===module){
 for(let m=8;m<=15;m++){
   let cnt=[],num=0
   for(let p of plans(3,m)){cnt[p.length]=(cnt[p.length]||0)+1;num++}
   console.log(m,num,cnt)
 }
}


