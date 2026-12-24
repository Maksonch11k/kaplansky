'use strict'
const {native,decode}=require('./backend.cjs')
// The table is private to the worker. Use exact dense labels, including
// the edge order. A hash or a graph profile alone never proves a conflict.
const local=new Map()
function project(edges,k,last){
  const c=new Map(),r=new Map(),out=[0]
  const id=(t,x)=>{if(!t.has(x))t.set(x,t.size);return t.get(x)}
  for(let i=4*(k-last);i<4*k;i+=4)
    out.push(id(c,edges[i]),id(c,edges[i+1]),id(r,edges[i+2]),id(r,edges[i+3]))
  return {out,cols:c.size,rows:r.size}
}
function verify(out){
  if(out[0]!==0||!native?.rule)return false
  return native.rule(Int32Array.from(out),0)===1
}
function remember(out,result){
  if(local.size>=16384)local.clear()
  local.set(out.join(','),result)
}
function importRule(out){
  if(verify(out))remember(out,true)
}
function tester(n,m,edges,stats,hooks,active=()=>m){
  const packed=new Int32Array(4096)
  function group(k){
    if(Math.max(n,m)>32)return false
    stats.groupChecks++
    if(!native){
      const E=Array.from({length:k},(_,i)=>Array.from(edges.subarray(4*i,4*i+4)))
      return require('./group.cjs').reject(n,m,E,stats,hooks.learning?hooks:{})
    }
    let code=native.probe(n,active(),edges,k,packed)
    if(code===3){
      const rank=packed[0],words=decode(packed)
      const hit=hooks.learning&&hooks.lookup?.(rank,words,n*m/2-k)
      if(hit==='failed'||hit==='solvable'){stats.memoHits++;return true}
      code=native.certificate(packed)
      if(code===2||code===4){
        if(hooks.learning)hooks.record?.(rank,words,code===4?'failed':'solvable')
      }
      if(code>=0)native.remember(packed,code)
    }
    if(code<0)stats.unknownChecks++
    return code===1||code===2||code===4
  }
  function window(k,count,force){
    const {out,cols,rows}=project(edges,k,count)
    // An inexpensive proposal filter. A miss or timeout keeps the branch.
    if(!force&&(rows>count||cols>count))return false
    stats.ruleChecks++
    const key=out.join(',')
    const cached=hooks.learning?local.get(key):undefined
    if(cached!==undefined){
      if(cached){
        stats.byRule++
        hooks.onUse?.(out,n*m/2-k)
      }
      return cached
    }
    stats.ruleProofs++
    const result=verify(out)
    if(hooks.learning){
      remember(out,result)
      if(result){stats.learnedRules++;hooks.onRule?.(out)}
    }
    return result
  }
  const matched=hooks.indexed74?new Int32Array(73):null
  function indexed(k,early){
    if(!matched||k<2)return false
    if(early){
      stats.checks74=(stats.checks74||0)+1
      stats.ruleChecks++
    }
    const size=native.match74(n,m,k,+early,edges,matched)
    if(size<0)throw Error('Ошибка проверки запретов')
    if(!size)return false
    stats.byRule++
    stats.hits74=(stats.hits74||0)+1
    if(early)stats.last74=(stats.last74||0)+1
    hooks.onUse?.(Array.from(matched.subarray(0,size)),n*m-2*k)
    return true
  }
  function propose(k){
    if(k<2||!hooks.fullLearning||!hooks.learning||!hooks.onConflict)return
    // A window can omit essential edges. Submit only as a hypothesis.
    // Scope 0 requests an unconditional proof, even for very large grids.
    const {out,rows}=project(edges,k,Math.min(18,k))
    if(rows===n)out[0]=n
    hooks.onConflict(out)
  }
  const reject=(k,cycle,shift,prepared=false)=>{
    if(!prepared&&indexed(k,true))return true
    if(cycle||shift){
      propose(k)
      if(cycle)stats.byCycle++
      else stats.byShiftClass++
      if(native?.rule&&hooks.learning&&k>=2)window(k,Math.min(4,k),true)
      return true
    }
    if(indexed(k,false))return true
    if(group(k)){propose(k);stats.byTreeGroup++;return true}
    if(native?.rule&&(Math.max(n,m)>32||hooks.learning)){
      for(const size of [4,10,18]){
        if(k>=size&&window(k,size,false)){stats.byWindow++;return true}
      }
    }
    return false
  }
  reject.preview=k=>indexed(k,true)
  reject.propose=propose
  return reject
}
module.exports={tester,importRule,project,verify}
