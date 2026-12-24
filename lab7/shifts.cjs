'use strict'
// Explicit directed equality graph, no union-find and no rollback.
const assert=require('node:assert/strict')
const {Shifts}=require('../engine/shifts7.cjs')
function reference(n,E){
  const graph=new Map()
  function get(a,b){
    const key=a+','+b
    if(!graph.has(key))graph.set(key,{a,b,arcs:[],seen:false})
    return graph.get(key)
  }
  for(const [i,j,r,s] of E){
    const connect=(a,b)=>{a.arcs.push(b);b.arcs.push(a)}
    connect(get(n+i,n+j),get(r,s));connect(get(n+j,n+i),get(s,r))
  }
  for(const v of graph.values())if(!v.seen){
    const todo=[v],from=new Map(),to=new Set()
    while(todo.length){
      const w=todo.pop()
      if(w.seen)continue
      w.seen=true
      if(from.has(w.a)||to.has(w.b))return false
      from.set(w.a,w.b);to.add(w.b);todo.push(...w.arcs)
    }
    for(const a of from.keys()){
      let s=a
      for(let d=0;d<=from.size;d++)s=from.get(s)
      if(s!==undefined)return false
    }
  }
  return true
}
let seed=17,checks=0,conflicts=0
function draw(n){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return (seed>>>8)%n}
for(const [n,m] of [[4,4],[5,7],[10,10],[19,31],[1000,1000]]){
  const shifts=new Shifts(n,m),E=[]
  const undo=()=>{E.pop();shifts.undo(E.length)}
  for(let k=0;k<2000;k++){
    if(E.length===Math.min(Math.floor(n*m/2),36)||E.length&&draw(7)<2){undo();continue}
    const label=d=>d===1000?999-draw(11):draw(d)
    const i=label(m),r=label(n)
    let j=label(m),s=label(n)
    if(i===j||r===s)continue
    E.push([i,j,r,s])
    const ok=shifts.add(E.length-1,i,j,r,s)
    assert.equal(ok,reference(n,E),JSON.stringify({n,m,k,E}))
    checks++
    if(!ok){conflicts++;undo()}
  }
  while(E.length)undo()
  assert(!shifts.parent.some(Boolean)&&!shifts.weight.some(Boolean))
}
assert(conflicts>0)
console.log({checks,conflicts})
