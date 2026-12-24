'use strict'
// Two parents only propose a common subset. Its consequence is checked
// in a fresh presentation, with none of the parents' results as premises.
const {prove,rule,system}=require('./verify.cjs')
const {canonical}=require('./index.cjs')
function dense(pairs){
  const c=new Map(),r=new Map(),out=[]
  const id=(m,x)=>{if(!m.has(x))m.set(x,m.size);return m.get(x)}
  for(const [a,b,x,y] of pairs)out.push(id(c,a),id(c,b),id(r,x),id(r,y))
  let p=[0,...out]
  if(rule(p))return p
  p[0]=r.size
  if(rule(p))return p
}
function parts(key,kind){
  if(kind===1){
    const a=JSON.parse(key),m=new Map()
    for(let i=1;i<a.length;i+=4){
      const [x,y,a1,b1]=a.slice(i,i+4)
      const row=x<y?[x,y,a1,b1]:[y,x,b1,a1]
      m.set(row.join(','),row)
    }
    return {prefix:'P',m,key}
  }
  const value=system(key)
  if(!value)return
  const [rank,R]=value
  if(rank>3||R.length<2||R.length>10||R.some(w=>w.length>48))return
  const m=new Map(R.map(w=>[canonical(w),w]))
  return {prefix:'G'+rank,rank,m,key}
}
class Generalizer {
  constructor(limit=8192){this.recent=new Map();this.limit=limit;this.trials=0}
  add(key,kind,budget){
    const a=parts(key,kind)
    if(!a||a.m.size<2)return
    let best=[],peer
    for(const literal of a.m.keys()){
      const slot=a.prefix+'|'+literal
      const b=this.recent.get(slot)
      this.recent.delete(slot)
      this.recent.set(slot,a)
      if(this.recent.size>this.limit)this.recent.delete(this.recent.keys().next().value)
      if(!b||a.key===b.key||b===peer)continue
      const common=[]
      for(const [k,v] of a.m)if(b.m.has(k))common.push(v)
      if(common.length>best.length&&common.length<Math.min(a.m.size,b.m.size)){
        best=common;peer=b
      }
    }
    const least=kind===1?2:1
    if(!peer||best.length<least||budget.left<=0)return
    const test=rows=>{
      if(!rows.length||--budget.left<0)return
      ++this.trials
      if(kind===1){
        const p=dense(rows)
        if(p)return [JSON.stringify(p),'pair']
      }else{
        const reason=prove(a.rank,rows)
        if(reason)return [JSON.stringify([a.rank,rows]),reason]
      }
    }
    let proof=test(best)
    if(!proof)return
    // Keep an already verified result if the optional reduction runs out.
    for(let i=best.length-1;i>=0&&best.length>least&&budget.left>0;i--){
      const sub=best.slice();sub.splice(i,1)
      const candidate=test(sub)
      if(candidate){best=sub;proof=candidate}
    }
    return {key:proof[0],reason:proof[1],parents:[key,peer.key]}
  }
}
module.exports={Generalizer}
