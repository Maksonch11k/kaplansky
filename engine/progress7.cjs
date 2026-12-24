'use strict'
// A coordinate belongs to the next unvisited option, never to the deepest
// pairing seen so far. These numbers must not participate in proof decisions.
function bits(x){
  x-=(x>>>1)&0x55555555
  x=(x&0x33333333)+((x>>>2)&0x33333333)
  return Math.imul((x+(x>>>4))&0x0f0f0f0f,0x01010101)>>>24
}
// Pack the number of labels below the chosen one and the domain size.
// A side is at most 1000, so ten bits suffice for each counter.
function labels(axis,from,to){
  const {available,stride}=axis,offset=from*stride,last=to>>>5
  let less=0,count=0
  for(let i=0;i<stride;i++){
    const word=available[offset+i]
    count+=bits(word)
    if(i<last)less=count
    else if(i===last)less+=bits(word&((1<<(to&31))-1))
  }
  return (less<<10)|count
}
function addLog(a,b){
  if(a===-Infinity)return b
  if(b===-Infinity)return a
  return Math.max(a,b)+Math.log10(1+10**(-Math.abs(a-b)))
}
function meter(rows,cols,total){
  const rank=new Uint32Array(total),width=new Uint32Array(total)
  function pair(k,i,j,r,s){
    // Give each pair of labels with remaining link capacity equal weight.
    // Occupied cells, symmetry, joint quotas and proof filters close their
    // slots at once. The search skips those slots without changing order.
    const a=labels(cols,i,j),b=labels(rows,r,s)
    rank[k]=(a>>>10)*(b&1023)+(b>>>10)
    width[k]=(a&1023)*(b&1023)
  }
  function report(path,blocks,base,frames,steps,previous,section){
    let f=0,local=null,log=-Infinity
    // Zoom to the subtree just above the first pair changed since the
    // preceding checkpoint. Hold it until it closes. Long quiet periods
    // may zoom in again, but the branch coordinate is always independent.
    let common=0
    if(previous)while(common<path.length&&common<previous.length&&previous[common]===path[common])common++
    const shared=common-base
    const keep=section&&shared>=section.prefix&&section.still<12
    const prefix=keep?section.prefix:Math.max(0,shared-1)

    // Fold from the deepest digit. When a prefix consists of first
    // choices its length can dwarf the floating point exponent range.
    for(let k=path.length-base-1;k>=0;k--){
      const size=width[k],r=rank[k]
      if(size!==1){
        if(r)log=Math.log10(r+f)-Math.log10(size)
        else if(log!==-Infinity)log-=Math.log10(size)
        f=(r+f)/size
      }
      if(k===prefix){
        const fraction=Math.min(1-Number.EPSILON,f)
        const same=section&&prefix===section.prefix&&shared>=prefix
        local={prefix,fraction,still:same&&Math.floor(fraction*10000)===Math.floor(section.fraction*10000)?section.still+1:0}
      }
    }
    for(let d=Math.min(path.length,base)-1;d>=blocks;d--){
      const {logOffset,logWidth}=steps[d-blocks]
      log=addLog(logOffset,logWidth+log)
    }
    for(let d=Math.min(path.length,blocks)-1;d>=0;d--){
      const count=frames[d].hi-frames[d].lo+1
      if(count>1)log=(path[d]?Math.log10(path[d]+10**log):log)-Math.log10(count)
    }
    const pos=Math.min(1-Number.EPSILON,10**log)
    return {pos,logPos:log===-Infinity?null:Math.min(0,log),local}
  }
  return {pair,report}
}
module.exports={meter,addLog}
