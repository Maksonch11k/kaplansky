'use strict'
// Refine a loopless weighted graph by splitting ONE vertex at a time.
// For each current neighbour j the old weight w[j] becomes x[j],w[j]-x[j].
// Their sum over j is prescribed by the two children's outside degrees.
// The last neighbour is forced. No list of possible matrices is built.
const index=(x,y)=>x>y?x*(x-1)/2+y:y*(y-1)/2+x
const get=(axis,x,y)=>x===y?0:axis.links[index(x,y)]
const cap=(a,b,d)=>a===1&&b===1?d-1:Math.min(a,b)*d
function same(a,b){
  return a.size===b.size&&a.e===b.e&&(a.size<=2||same(a.left,b.left)&&same(a.right,b.right))
}
function plan(axis){
  const n=axis.size
  const byId=axis.leaves.concat(axis.nodes.filter(v=>v.size>1))
  byId.forEach((v,i)=>{v.id=i})
  axis.links=new Int32Array(byId.length*(byId.length-1)/2)
  axis.byId=byId
  const frontier=[axis.root.left,axis.root.right],queue=frontier.slice(),steps=[]
  for(let k=0;k<queue.length;k++){
    const v=queue[k]
    if(v.size===1)continue
    const at=frontier.indexOf(v)
    const neighbours=Uint16Array.from(frontier.filter(w=>w!==v),w=>w.id)
    steps.push({axis,v,neighbours})
    frontier.splice(at,1,v.left,v.right)
    queue.push(v.left,v.right)
  }
  // Leaf pairs with nonzero residual weight, rebuilt once per full graph.
  axis.stride=Math.ceil(n/32)
  axis.available=new Uint32Array(axis.stride*n)
  return steps
}
function start(axis){
  for(const v of axis.nodes)if(v.left){
    axis.links[index(v.left.id,v.right.id)]=v.cross
    v.equalChildren=same(v.left,v.right)
  }
}
function activate(axis){
  const {available,stride,size,links}=axis
  available.fill(0)
  for(let x=1,k=0;x<size;x++)for(let y=0;y<x;y++,k++)if(links[k]){
    available[x*stride+(y>>>5)]|=1<<(y&31)
    available[y*stride+(x>>>5)]|=1<<(x&31)
  }
}
// For concrete pairs, testing the exact leaf weight subsumes testing
// every aggregate quota on the path from the leaf to its ancestors.
function next(axis,u,v,stats){
  if(v>=axis.size)return axis.size
  const {available,stride,size}=axis
  const begin=u*stride
  let word=v>>>5,bits=available[begin+word]&(-1<<(v&31))
  while(!bits&&++word<stride)bits=available[begin+word]
  const end=bits?32*word+31-Math.clz32(bits&-bits):size
  stats.skippedLabels+=end-v
  return end
}
function change(axis,x,y,delta){
  const {links,available,stride}=axis
  const k=index(x,y),before=links[k]
  links[k]+=delta
  if(links[k]<0)throw Error('Exhausted link')
  if(!before||!links[k]){
    available[x*stride+(y>>>5)]^=1<<(y&31)
    available[y*stride+(x>>>5)]^=1<<(x&31)
  }
}
// An automorphism of the two bare trees need not preserve the new
// edge weights. Check the actual leaf matrix before skipping any orbit.
function exchangeable(axis,v){
  if(!v.equalChildren)return false
  const h=v.left.size
  for(let i=v.lo;i<v.right.lo;i++)for(let j=0;j<axis.size;j++){
    const alt=j<v.lo||j>=v.hi?j:j<v.right.lo?j+h:j-h
    if(get(axis,i,j)!==get(axis,i+h,alt))return false
  }
  return true
}
function four(axis){
  const {left:a,right:b}=axis.root
  const x=a.left?[a.left,a.right]:[a],y=b.left?[b.left,b.right]:[b]
  // These are the original budgets. Read from leaf sums to cover odd
  // trees too, where one side could have stayed a single vertex.
  return x.map(u=>y.map(v=>{
    let s=0
    for(let i=u.lo;i<u.hi;i++)for(let j=v.lo;j<v.hi;j++)s+=get(axis,i,j)
    return s
  }))
}
function create(rows,cols){
  const a=plan(cols),b=plan(rows),steps=[]
  for(let i=0;i<Math.max(a.length,b.length);i++){
    if(a[i])steps.push(a[i])
    if(b[i])steps.push(b[i])
  }
  const len=Math.max(rows.size,cols.size)+1
  const low=new Int32Array(len),high=new Int32Array(len)
  // Tokens are fixed-width base-36 ordinals with trailing zeroes omitted.
  // Empty string = first allocation. Lexicographic order is the DFS order,
  // even when a split admits far more than 2^53 different allocations.
  function valid(k,token){
    return typeof token==='string'&&token.length<=4*steps[k].neighbours.length&&
      token.length%4===0&&(!token||!token.endsWith('0000')&&/^[0-9a-z]+$/.test(token))
  }
  function distribute(k,token,write,measure){
    const {v,neighbours,axis}=steps[k],{links,byId,degree}=axis
    const L=v.left,R=v.right,h=neighbours.length
    let need=L.exit-v.cross,left=v.exit
    low[h]=high[h]=0
    for(let j=h-1;j>=0;j--){
      const u=neighbours[j],w=links[index(v.id,u)],size=byId[u].size
      const lo=Math.max(0,w-cap(R.size,size,degree))
      const hi=Math.min(w,cap(L.size,size,degree))
      if(hi<lo)return null
      low[j]=low[j+1]+lo;high[j]=high[j+1]+hi
    }
    if(need<low[0]||need>high[0])return null
    let tie=v.equalChildren,pivot=-1,ordinal=0
    // Each neighbour is one decision, even for an allocation too large
    // for a single integer rank. Keep logarithms for very deep paths.
    let offset=0,logWidth=0,logOffset=-Infinity
    for(let j=0;j<h;j++){
      const u=neighbours[j],w=links[index(v.id,u)]
      // Equal ordered children may be exchanged before either is
      // refined. Keep the lexicographically larger vector on the left.
      const lo=Math.max(low[j]-low[j+1],need-high[j+1],tie?Math.ceil(w/2):0)
      const hi=Math.min(high[j]-high[j+1],need-low[j+1])
      const t=4*j<token.length?parseInt(token.slice(4*j,4*j+4),36):0
      if(t>hi-lo)return null
      if(t<hi-lo){pivot=j;ordinal=t+1}
      if(measure&&hi>lo){
        logWidth-=Math.log10(hi-lo+1)
        if(t){
          // Normalise the first nonzero digit before accumulating its tail.
          if(!offset)logOffset=logWidth
          offset+=t*10**(logWidth-logOffset)
        }
      }
      const first=left?Math.min(hi,Math.max(lo,Math.round(need*w/left))):lo
      const x=lo+(first-lo+t)%(hi-lo+1)
      if(write){
        links[index(L.id,u)]=x
        links[index(R.id,u)]=w-x
      }
      tie=tie&&2*x===w
      need-=x;left-=w
    }
    if(left||need)throw Error('Invalid cross-block totals')
    if(measure){
      measure.logWidth=logWidth
      measure.logOffset=logOffset+Math.log10(offset)
    }
    if(write)return true
    if(pivot<0)return null
    return token.slice(0,4*pivot).padEnd(4*pivot,'0')+ordinal.toString(36).padStart(4,'0')
  }
  return {steps,valid,start(){start(rows);start(cols)},
    apply:(k,t,measure)=>distribute(k,t,true,measure)===true,
    measure:(k,t,out)=>distribute(k,t,false,out),
    after:(k,t)=>distribute(k,t,false)??-1}
}
module.exports={create,activate,exchangeable,next,change,get,four}
