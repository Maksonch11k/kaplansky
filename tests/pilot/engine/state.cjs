'use strict'
// A matched cell u stores its partner's row and column separately. All
// arrays use column-major offsets, including the transposed constraints.
function createState(n,m,canonical) {
  const size=n*m, special=n===6&&m===10||n===10&&m===6
  const need=special?3:2, want=Math.ceil(3*n/m)
  const target=new Int32Array(size).fill(-1), other=new Int32Array(size).fill(-1)
  const degree=new Int32Array(m), rows=new Int32Array(n)
  const closedR=new Int32Array(n), closedC=new Int32Array(m)
  const unmarkedR=new Int32Array(n), unmarkedC=new Int32Array(m)
  const incomingR=new Int32Array(size), incomingC=new Int32Array(size)
  const links=new Int32Array(m*m), repeated=new Int32Array(m), duplicate=new Int32Array(m), mutual=new Int32Array(m)
  const links2=new Int32Array(m), incoming2=new Int32Array(m)

  // Search both orientations only when their catalogues agree.
  // Transposition of products replaces (A,B) by (B^-1,A^-1).
  const square=canonical&&n===m
  const twoPaths=(a,b)=>b<8 || a===4&&b<=15 || a>=5&&a<=8&&b<=10
  const dual=twoPaths(m,n)||square
  const hardDual=m-(twoPaths(m,n)?2:1)
  const rowLinks=dual?new Int32Array(n*n):null,rowScore=square?new Int32Array(n):null
  const rowDefect=square?new Int32Array(n):null
  const tip=square?new Int32Array(size):null
  // chains counts directed walks of length two, including both
  // orientations of a reciprocal pair.
  const chains=new Int32Array(m)
  let depth=0
  let bad=0,rank=0
  function marksCol(i,d) {
    const base=i*n
    for(let p=0;p<n;p++){
      if(target[base+target[base+p]]===p&&incomingR[base+p]===1){
        if((unmarkedR[p]+=d)===(d===1?m-2:m-3))bad+=d
      }
    }
  }
  function marksRow(p,d) {
    for(let i=0;i<m;i++){
      const u=i*n+p
      if(other[other[u]*n+p]===i&&incomingC[u]===1){
        if((unmarkedC[i]+=d)===(d===1?n-2:n-3))bad+=d
      }
    }
  }
  function arrow(i,j,p,q,d){
    const u=i*n+p,a=i*n+q,b=j*n+p
    if(d===-1){
      if(degree[i]===n)marksCol(i,-1)
      if(rows[p]===m)marksRow(p,-1)
    }
    chains[i]+=d*(incomingR[u]+ +(target[a]>=0))
    if(target[a]===p){
      closedR[p]+=d;closedR[q]+=d;mutual[i]+=2*d
    }
    if(other[b]===i){closedC[i]+=d;closedC[j]+=d}
    const r=incomingR[a]+=d,c=links[i*m+j]+=d,threshold=d===1?1:0
    if(r>threshold)duplicate[i]+=d
    if(c>threshold)repeated[i]+=d
    if(r===threshold+1)incoming2[i]+=d
    if(c===threshold+1)links2[i]+=d
    const inc=incomingC[b]+=d
    if(dual)rowLinks[p*n+q]+=d
    if(square){
      const count=rowLinks[p*n+q]
      // Aggregate the transposed version of score(). The second
      // appearance earns the bonus and later appearances only the base.
      let diff=other[b]===i?116:0
      if(inc>threshold)diff+=inc===threshold+1?5:2
      if(count>threshold)diff+=count===threshold+1?34:28
      rowScore[p]+=d*diff
      rowDefect[p]+=d*(+(inc>threshold)+incomingC[u]+ +(other[b]>=0)-2*+(other[b]===i))
    }
    degree[i]+=d;rows[p]+=d
    target[u]=d===1?q:-1;other[u]=d===1?j:-1
    if(d===1){
      if(degree[i]===n)marksCol(i,1)
      if(rows[p]===m)marksRow(p,1)
    }
  }
  function add(i,j,p,q){if(square){tip[depth++]=p;tip[depth++]=q}arrow(i,j,p,q,1);arrow(j,i,q,p,1)}
  function remove(i,j,p,q){if(square)depth-=2;arrow(i,j,p,q,-1);arrow(j,i,q,p,-1)}
  // A non-identity shift with d-2 links splits d support elements
  // into two paths. The opposite support then needs at least 8 terms.
  // The extra finite cases have replayable block certificates.
  const tight=twoPaths(n,m)
  const hard=n-(tight?2:1)
  function outranks(i,p,a,linksBonus){
    const freq=incomingR[a], mutualHere=target[a]===p
    const correction=freq===1?(square?5:21):freq>1?2:0
    if(score(i)+linksBonus+correction+(mutualHere?(square?116:8):0)<=rank)return false
    if(n&1)return want<=2
    // A partial map extends to an involution iff it has no duplicate
    // targets or 2-step walks other than the reciprocal ones.
    return !!(duplicate[i]||freq||chains[i]-mutual[i]+incomingR[i*n+p]+ +(target[a]>=0)>2*mutualHere)
  }
  function fits(i,j,p,q) {
    const a=i*n+q,b=j*n+p
    const l=links[i*m+j]
    if(l+1>=hard || dual&&rowLinks[p*n+q]+1>=hardDual)return false
    if(canonical){
      const bonus=l===1?34:l>1?(square?28:14):0
      if(outranks(i,p,a,bonus)||outranks(j,q,b,bonus))return false
      if(square){
        const t=rowLinks[p*n+q],rBonus=t===1?34:t>1?28:0
        if(rowOutranks(p,i,j,b,rBonus)||rowOutranks(q,j,i,a,rBonus))return false
      }
    }
    const r=+(target[a]===p)+ +(target[b]===q)
    const s=+(other[b]===i)+ +(other[a]===j)
    if(r+Math.max(closedR[p],closedR[q])>m-need||
       s+Math.max(closedC[i],closedC[j])>n-need)return false
    // Each fixed nonidentity quotient acts by a partial injection with
    // no finite cycle. The proposed edge is the only possible new cycle.
    let x=q
    while(other[i*n+x]===j){
      x=target[i*n+x]
      if(x===p)return false
    }
    x=j
    while(target[x*n+p]===q){
      x=other[x*n+p]
      if(x===i)return false
    }
    return true
  }
  // A full map below threshold consists of transpositions, possibly
  // with one extra leaf. Test whether any such completion still fits.
  const mates=new Int32Array(n)
  function eligible(i) {
    if(!(n&1))return !!duplicate[i]||chains[i]>mutual[i]
    if(want<=2)return true
    if(duplicate[i]>(n&1))return true
    const base=i*n
    for(let leaf=n%2?0:-1;leaf<(n%2?n:0);leaf++){
      mates.fill(-1)
      let ok=true
      for(let p=0;p<n;p++){
        const q=target[base+p]
        if(q<0||p===leaf)continue
        if(q===leaf||(mates[p]>=0&&mates[p]!==q)||(mates[q]>=0&&mates[q]!==p)){ok=false;break}
        mates[p]=q;mates[q]=p
      }
      if(ok)return false
    }
    return true
  }
  // With n-1 steps of one quotient the entire support is a
  // geometric progression. Two paths of equal length factor, too.
  function regular(i,j) {
    const k=links[i*m+j]
    if(k>=hard)return true
    if(k<n-2||n%2!==0)return false
    for(let p=0;p<n;p++){
      if(other[j*n+p]===i)continue
      let length=1,x=p
      while(other[i*n+x]===j){length++;x=target[i*n+x]}
      if(length*2!==n)return false
    }
    return true
  }
  // With n=m and even area a row with fewer than three marks
  // is an involution. Check whether known arrows can still extend to one.
  function rowBeaten(p){
    return rowScore[p]>rank&&rowDefect[p]>0
  }
  function rowOutranks(p,i,j,b,bonus){
    const freq=incomingC[b], mutualHere=other[b]===i
    if(rowScore[p]+bonus+(freq===1?5:freq>1?2:0)+(mutualHere?116:0)<=rank)return false
    return rowDefect[p]+ +(freq>0)+incomingC[i*n+p]+ +(other[b]>=0)>2*mutualHere
  }
  function score(i){
    if(square)return 28*repeated[i]+2*duplicate[i]+58*mutual[i]+6*links2[i]+3*incoming2[i]
    return 14*repeated[i]+2*duplicate[i]+4*mutual[i]+20*links2[i]+19*incoming2[i]
  }
  function beaten(i){return score(i)>rank&&eligible(i)}
  function seal(){rank=score(0)}
  function excluded(i,j){
    if(bad)return true
    if(i>=0&&links[i*m+j]>=n-2&&regular(i,j))return true
    if(square&&i>=0&&depth){
      const p=tip[depth-2],q=tip[depth-1]
      if(rowBeaten(p)||rowBeaten(q))return true
    }
    if(i<0){
      if(square)for(let p=0;p<n;p++)if(rowBeaten(p))return true
      if(dual)for(const d of rowLinks)if(d>=hardDual)return true
      for(const r of closedR)if(r>m-need)return true
      for(const s of closedC)if(s>n-need)return true
      if(canonical)for(let k=1;k<m;k++)if(beaten(k)||regular(0,k))return true
      return false
    }
    return canonical&&(beaten(i)||beaten(j))
  }
  return {target,other,degree,add,remove,fits,seal,excluded}
}
module.exports={createState}

