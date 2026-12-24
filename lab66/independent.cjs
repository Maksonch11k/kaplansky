'use strict'
const assert=require('node:assert/strict')
const {analyse,generate}=require('./canonical.cjs')
function permutations(n){
  const list=[],p=[]
  function go(){
    if(p.length===n)list.push(p.slice())
    else for(let i=0;i<n;++i)if(!p.includes(i)){p.push(i);go();p.pop()}
  }
  go()
  return list
}
// Reference action of S_n x S_m. Neither nauty nor Turbo participates
// in the enumeration of the labelled matchings or their reference keys.
function check(n,m,d){
  const N=n*m,actions=[]
  for(const rows of permutations(n))for(const cols of permutations(m))
    actions.push(Array.from({length:N},(_,x)=>cols[Math.floor(x/n)]*n+rows[x%n]))
  function key(edges,g){
    return edges.map(([a,b])=>{
      const x=g[a],y=g[b]
      return Math.min(x,y)*N+Math.max(x,y)
    }).sort((a,b)=>a-b).join(',')
  }
  const expected=Array.from({length:d+1},()=>new Set())
  function canon(edges){
    let best=null
    for(const g of actions){
      const k=key(edges,g)
      if(best===null||k<best)best=k
    }
    return best
  }
  const edges=[]
  let labelled=0,stabilisers=0
  function match(mask){
    if(edges.length===d||!mask){
      ++labelled
      expected[edges.length].add(canon(edges))
      return
    }
    const a=31-Math.clz32(mask)
    mask^=1<<a
    match(mask)
    for(let b=0;b<a;b++)if(mask>>b&1&&a%n!==b%n&&Math.floor(a/n)!==Math.floor(b/n)){
      edges.push([a,b])
      match(mask^(1<<b))
      edges.pop()
    }
  }
  match((1<<N)-1)
  const actual=generate(n,m,d,E=>{
    const pairs=E.map(([i,j,p,q])=>[i*n+p,j*n+q])
    assert(expected[E.length].delete(canon(pairs)),'extra or repeated isomorphism class')
    // Test the production stabiliser, including every free pivot and
    // correlations between row and column permutations.
    const original=key(pairs,actions[0])
    const aut=actions.filter(g=>g[0]<n&&key(pairs,g)===original)
    for(let pivot=0;pivot<N;pivot++)if(!pairs.some(p=>p.includes(pivot))){
      const group=aut.filter(g=>g[pivot]===pivot)
      const want=Array.from({length:N},(_,x)=>Math.min(...group.map(g=>g[x])))
      assert.deepEqual([...analyse(n,m,E,2,pivot).cells],want)
      ++stabilisers
    }
  })
  assert(expected.every(x=>!x.size),'missing isomorphism class')
  return {n,m,labelled,counts:actual.counts,stabilisers}
}
module.exports={check}
