'use strict'
// Freeze common prefixes BEFORE timing either continuation. Both engines
// get the actual cells and all remaining partners, without any matrix.
const {control}=require('./inputs.cjs')
const assert=require('node:assert/strict')
const prior='../../../turbo66/Turbo66/engine/'
const t=require('../engine/turbo.cjs')
function parent66(sample){
  const state=require(prior+'state.cjs').createState(10,10,true)
  const E=sample.E.slice()
  let active=1
  function add(e){state.add(...e);active=Math.max(active,e[0]+1,e[1]+1)}
  E.forEach(add);state.seal()
  // The final digit describes the *next*, untested child. Drop it.
  for(const k of sample.until.path.slice(0,-1)){
    const first=state.target.indexOf(-1),u=Math.floor(first/10),p=first%10
    const list=[]
    for(let v=u+1;v<Math.min(10,Math.max(u+1,active)+1);v++)for(let q=0;q<10;q++)
      if(q!==p && state.target[v*10+q]===-1 && state.fits(u,v,p,q))list.push([u,v,p,q])
    assert(list[k])
    E.push(list[k]);add(list[k])
  }
  return E
}
const earlier=control.filter(s=>s.until)
const later=require('./survey.json').rows.filter(x=>x.denseTail)
assert.equal(earlier.length,54);assert(later.length>=54)
const out=[]
for(let i=0;i<earlier.length;i++){
  const prev=earlier[i],E=parent66(prev)
  out.push({origin:'6.6',id:prev.ordinal,E})
  const e=later[Math.floor((i+.5)*later.length/earlier.length)]
  t.enumerateRange(10,10,e.id,1,root=>{
    const x=t.slice(10,10,root,null,4096,{local:true})
    assert(x.stats.denseTail>0)
    out.push({origin:'6.7',id:e.id+1,E:x.preview})
  })
}
console.log(JSON.stringify(out))
