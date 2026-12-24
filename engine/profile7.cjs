'use strict'
// A vertex is a row or a column, an edge is one matched pair of cells.
// Every full diagram gives two loopless regular multigraphs.
function check(n,m){
  if(![n,m].every(i=>Number.isSafeInteger(i)&&i>=3&&i<=1000)||n*m%2)
    throw RangeError('Tree7 requires 3..1000 on each side and an even area')
}
const capacity=(s,d)=>s===1?0:s===2?d-1:Math.floor(s*d/2)
const average=(p,k,e)=>Math.ceil(e*k*(k-1)/(p*(p-1)))
// Immediate children of any node can be labelled so the left child
// maximizes e among all a-subsets. In particular it meets the average.
// When p=2, x=y=0 are implicit. Children of size 1 have no inner edges.
function band(n,m,index){
  check(n,m)
  const a=Math.ceil(m/2),lo=average(m,a,n*m/2),hi=capacity(a,n)
  const width=hi-lo+1,count=Math.min(64,width)
  if(index===undefined)return {lo,hi,count}
  if(!Number.isInteger(index)||index<0||index>=count)throw RangeError('Invalid band')
  return {lo:lo+Math.floor(index*width/count),hi:lo+Math.floor((index+1)*width/count)-1}
}
function inventory(n,m){
  const {lo,hi,count}=band(n,m)
  return {n,m,chosen:String(count),retained:count,types:count,maps:null,ordered:null,
          dense67:true,tree7:true,lo,hi}
}
function enumerate(n,m,first,count,visit){
  const end=Math.min(band(n,m).count,first+count)
  let made=0
  for(let i=first;i<end;i++){
    made++
    if(visit({tree7:i,...band(n,m,i)})===false)break
  }
  return made
}
function assign(node,e){
  node.e=node.need=e
  node.exit=node.size*node.degree-2*e
  if(node.size===2)node.cross=e
}
function tree(size,degree){
  const leaves=[],nodes=[],splits=[]
  function make(lo,hi,up){
    const v={lo,hi,size:hi-lo,degree,up,left:null,right:null,e:0,exit:0,cross:0}
    nodes.push(v)
    if(v.size===1){leaves.push(v);assign(v,0)}
    else{
      if(v.size>2)splits.push(v)
      const mid=lo+Math.ceil(v.size/2)
      v.left=make(lo,mid,v);v.right=make(mid,hi,v)
    }
    return v
  }
  const root=make(0,size,null)
  assign(root,size*degree/2)
  return {root,leaves,nodes,splits,size,degree}
}
// A cache key contains the full arithmetic subproblem. Reuse intervals
// between both axes and different ancestors, never a partial DFS result.
const intervals=new Map()
function right(v,x,stats){
  const a=v.left.size,b=v.right.size,e=v.e,d=v.degree
  const key=[a,b,d,e,x].join('/')
  let r=intervals.get(key)
  if(r){
    stats.profileHits++
    if(r.hi<r.lo)stats.blockHits++
    return r
  }
  // With c=e-x-y, 0<=c<=min(ad-2x,bd-2y). Exchanging a
  // uniformly chosen pair of vertices gives (a-1)c <= 2bx.
  // For a=b+1 the right block plus any left vertex has <=x edges.
  const lo=Math.max(0,x+e-a*d,e-x-Math.floor(2*b*x/(a-1)))
  const hi=Math.min(capacity(b,d),e-x,x+b*d-e,x,
                    a===b?x:Math.floor(((a+1)*x-e)/(a-1)))
  const mean=Math.round(e*b*(b-1)/(v.size*(v.size-1)))
  r={lo,hi,start:Math.min(hi,Math.max(lo,mean))}
  if(intervals.size>=32768)intervals.clear()
  intervals.set(key,r)
  if(hi<lo)stats.learnedBlocks++
  return r
}
function profile(n,m,root,stats){
  const {lo,hi}=band(n,m,root.tree7)
  if(lo!==root.lo||hi!==root.hi)throw Error('Incorrect Tree7 root')
  const rows=tree(n,m),cols=tree(m,n),steps=[]
  // Interleave the two preorder traversals. Both trees are fixed before
  // the first product equation. The ordinal is always relative to its range.
  for(let i=0;i<Math.max(rows.splits.length,cols.splits.length);i++){
    for(const v of [cols.splits[i],rows.splits[i]])if(v){
      steps.push({v,left:true})
      if(v.up&&v.right.size>1)steps.push({v,left:false})
    }
  }
  function frame(d){
    const {v,left}=steps[d]
    if(!left)return right(v,v.left.e,stats)
    const a=v.left.size
    let low=average(v.size,a,v.e),high=Math.min(capacity(a,v.degree),v.e)
    if(v===cols.root){low=lo;high=hi}
    // Transpose plus inversion gives a solution of the same size.
    if(v===rows.root&&n===m)high=Math.min(high,cols.root.left.e)
    // Equal-size, equal-mass sibling subtrees can exchange places.
    if(v.up&&v===v.up.right&&v.size===v.up.left.size&&v.e===v.up.left.e)
      high=Math.min(high,v.up.left.left.e)
    return {lo:low,hi:high,start:low}
  }
  function take(d,f,t){
    const {v,left}=steps[d]
    const weight=f.lo+((f.start-f.lo+t)%(f.hi-f.lo+1))
    if(left){
      assign(v.left,weight)
      if(v.up&&v.right.size>1)return true
      const r=right(v,weight,stats)
      if(r.hi<r.lo)return false
      if(r.lo!==r.hi)throw Error('Indeterminate root cut')
      assign(v.right,r.lo)
    }else assign(v.right,weight)
    v.cross=v.e-v.left.e-v.right.e
    return true
  }
  return {rows,cols,steps,frame,take}
}
// For one endpoint, find the next legal label without making a list.
// A saturated gate rules out the entire opposite interval in one step.
function next(axis,u,v,stats){
  const leaf=axis.leaves[u]
  while(v<axis.size){
    if(u===v){v++;continue}
    let s=leaf,blocked=false
    while(v<s.lo||v>=s.hi){
      if(!s.exit)blocked=true
      s=s.up
    }
    if(blocked||!s.cross){
      const end=(v<s.right.lo?s.left:s.right).hi
      stats.skippedLabels+=end-v
      v=end;continue
    }
    let end=v
    for(let w=axis.leaves[v];w!==s;w=w.up)if(!w.exit)end=w.hi
    if(end===v)return v
    stats.skippedLabels+=end-v
    v=end
  }
  return axis.size
}
function change(axis,u,v,delta){
  let s=axis.leaves[u]
  while(v<s.lo||v>=s.hi){s.exit+=delta;s=s.up}
  for(let w=axis.leaves[v];w!==s;w=w.up)w.exit+=delta
  s.cross+=delta
  for(;s;s=s.up)s.need+=delta
}
// Two completely unused sibling blocks with identical ordered
// profiles can exchange their labels. A comparison uses every descendant
// mass, including all the way down to the two-vertex blocks.
function mirrors(axis,compatible=()=>true){
  function same(a,b){
    return a.size===b.size&&a.e===b.e&&
      (a.size<=2||same(a.left,b.left)&&same(a.right,b.right))
  }
  function visit(v,outer){
    v.mirror=outer
    if(v.size===1)return
    visit(v.left,outer)
    visit(v.right,same(v.left,v.right)&&compatible(axis,v)?v:outer)
  }
  visit(axis.root,null)
}
function duplicateEnd(axis,p,q){
  let end=q
  for(let v=axis.leaves[q].mirror;v;v=v.mirror){
    // If the pivot lies inside the block the permutation moves it.
    if((p>=v.lo&&p<v.hi)||v.need!==v.e||v.exit!==v.size*v.degree-2*v.e)break
    end=v.hi
  }
  return end
}
module.exports={band,inventory,enumerate,profile,next,change,mirrors,duplicateEnd,capacity,average,right,tree,assign}
