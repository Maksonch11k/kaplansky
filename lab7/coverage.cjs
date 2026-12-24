'use strict'
// Test only the combinatorics. In this separate process, suppress the
// algebraic filters (a small actual zero divisor is not a suitable oracle).
const assert=require('node:assert/strict')
require('../engine/proof7.cjs').tester=()=>(_k,cycle)=>cycle
require('../engine/shifts7.cjs').Shifts=class { add(){return true} undo(){} }
const tree=require('../engine/hierarchy7.cjs')
const permutations=n=>{
  const out=[]
  function go(p){
    if(p.length===n)out.push(p)
    else for(let j=0;j<n;j++)if(!p.includes(j))go([...p,j])
  }
  go([])
  return out
}
function compare(n,m){
  const area=n*m
  const actions=[]
  for(const rows of permutations(n))for(const cols of permutations(m)){
    for(let swap=0;swap<=(n===m?1:0);swap++){
      actions.push(Array.from({length:area},(_,i)=>{
        const x=cols[Math.floor(i/n)],y=rows[i%n]
        return swap?y*m+x:x*n+y
      }))
    }
  }
  const names=new Map()
  function name(mate){
    const text=String.fromCharCode(...mate)
    if(names.has(text))return names.get(text)
    const code=names.size
    const copy=new Uint8Array(area)
    for(const a of actions){
      for(let i=0;i<area;i++)copy[a[i]]=a[mate[i]]
      names.set(String.fromCharCode(...copy),code)
    }
    return code
  }
  // Independent labelled recursion. The test for cyclic shifts works by
  // deleting sinks in each directed graph at a complete leaf.
  function acyclic(mate,transpose){
    const size=transpose?n:m,other=transpose?m:n
    const next=new Int32Array(other)
    for(let u=0;u<size;u++)for(let v=u+1;v<size;v++){
      next.fill(-1)
      for(let a=0;a<other;a++){
        const q=mate[transpose?a*n+u:u*n+a]
        const col=Math.floor(q/n),row=q%n
        if((transpose?row:col)===v)next[a]=transpose?col:row
      }
      let changed=true
      while(changed){
        changed=false
        for(let a=0;a<other;a++)if(next[a]!==-1&&next[next[a]]===-1){
          changed=true;next[a]=-1
        }
      }
      if(next.some(x=>x!==-1))return false
    }
    return true
  }
  const reference=new Set(),obtained=new Set()
  const mate=new Int32Array(area).fill(-1)
  let valid=0,visited=0
  function go(p){
    while(p<area&&mate[p]>=0)p++
    if(p===area){
      if(acyclic(mate,false)&&acyclic(mate,true)){valid++;reference.add(name(mate))}
      return
    }
    for(let q=p+1;q<area;q++){
      if(mate[q]>=0||q%n===p%n||Math.floor(p/n)===Math.floor(q/n))continue
      mate[p]=q;mate[q]=p
      go(p+1)
      mate[p]=mate[q]=-1
    }
  }
  go(0)
  function onOpen(E){
    assert.equal(E.length*2,area)
    mate.fill(-1)
    for(const [i,j,r,s] of E){
      const p=i*n+r,q=j*n+s
      assert(i!==j&&r!==s&&mate[p]===-1&&mate[q]===-1)
      mate[p]=q;mate[q]=p
    }
    assert(acyclic(mate,false)&&acyclic(mate,true))
    obtained.add(name(mate));visited++
  }
  tree.enumerate(n,m,0,64,root=>{
    let cursor=null
    do{
      const a=tree.slice(n,m,root,cursor,71,{onOpen})
      cursor=a.cursor
    }while(cursor)
  })
  assert(valid&&visited<valid)
  assert.deepEqual(obtained,reference)
  console.log({n,m,valid,visited,classes:reference.size})
}
compare(3,4)
compare(4,4)
