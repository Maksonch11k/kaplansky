'use strict'
// Input indices are zero-based, a pair is [column i,column j,row p,row q].
// All bounds apply to F2 and torsion-free groups only.
function limits(n,m) {
  return n===6&&m===10||n===10&&m===6?3:2
}

// Store both orientations in one fresh arena. An arrow stores its target+1,
// leaving zero for an absent arrow. Keys and maps keep their insertion order
// so even the first reason for an exclusion matches the reference.
function axis(width,height,arena,start) {
  const size=width*height
  const arrow=start,keys=arrow+size,incoming=keys+size
  const degree=incoming+size,order=degree+height
  const closed=order+height,unmarked=closed+width
  let used=0
  function add(i,p,q) {
    const base=i*width,cell=arrow+base+p
    if(arena[cell])throw Error('repeated cell')
    const count=arena[degree+i]||0
    if(!count)arena[order+used++]=i
    arena[degree+i]=count+1
    arena[keys+base+count]=p
    arena[cell]=q+1
    const to=incoming+base+q
    arena[to]=(arena[to]||0)+1
  }
  function scan(threshold) {
    if(height<3)return {reason:'marks'}
    for(let j=0;j<used;j++) {
      const i=arena[order+j],base=i*width,count=arena[degree+i]
      for(let k=0;k<count;k++) {
        const p=arena[keys+base+k],q=arena[arrow+base+p]-1
        if(arena[arrow+base+q]!==p+1)continue
        const z=(arena[closed+p]||0)+1
        if(z>height-threshold)return {reason:'openings',position:p}
        arena[closed+p]=z
        if(count===width && arena[incoming+base+p]===1) {
          const t=(arena[unmarked+p]||0)+1
          if(t>height-3)return {reason:'marks',position:p}
          arena[unmarked+p]=t
        }
      }
    }
    return null
  }
  return {add,scan,arrow,closed,end:unmarked+width}
}

function examine(n,m,E) {
  if(!Number.isSafeInteger(n)||!Number.isSafeInteger(m)||n<=0||m<=0||n*m>0xffffffff)throw Error('dimensions')
  const a=limits(n,m),b=limits(m,n)
  // Large inputs can be very sparse. Keep only the cells touched by E there.
  const cells=6*n*m+4*(n+m)
  const data=cells<=24576?new Uint16Array(cells):Object.create(null)
  const columns=axis(n,m,data,0),rows=axis(m,n,data,columns.end)
  for(const e of E) {
    const [i,j,p,q]=e
    if(e.length!==4||!Number.isSafeInteger(i)||!Number.isSafeInteger(j)||
        !Number.isSafeInteger(p)||!Number.isSafeInteger(q)||p===q||i===j||
        i<0||j<0||p<0||q<0||p>=n||q>=n||i>=m||j>=m)throw Error('match')
    columns.add(i,p,q)
    columns.add(j,q,p)
    rows.add(p,i,j)
    rows.add(q,j,i)
  }
  const A=columns.scan(a)
  if(A)return {excluded:true,axis:'rows',...A}
  const B=rows.scan(b)
  if(B)return {excluded:true,axis:'columns',...B}
  function fits(i,j,p,q) {
    const ar=rows.arrow,ac=columns.arrow
    if(i===j||p===q||data[ar+p*m+i]||data[ar+q*m+j])return false
    const r=+(data[ac+i*n+q]===p+1)+(data[ac+j*n+p]===q+1)
    const s=+(data[ar+p*m+j]===i+1)+(data[ar+q*m+i]===j+1)
    return r+Math.max(data[columns.closed+p]||0,data[columns.closed+q]||0)<=m-a&&
           s+Math.max(data[rows.closed+i]||0,data[rows.closed+j]||0)<=n-b
  }
  return {excluded:false,fits}
}
module.exports={examine}
