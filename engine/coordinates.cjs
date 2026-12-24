'use strict'
// A free word is represented by its reduced list of nonzero signed letters.
// Only append to newly created words: substitution can share whole old words.
function append(w,x) {
  if(w.length && w[w.length-1]===-x) w.pop()
  else w.push(x)
}

// Input already freely reduced. Strip inverse ends and take the primitive root.
function primitive(w) {
  let n=w.length, start=0
  while(start*2+1<n && w[start]===-w[n-1-start]) start++
  if(start) {
    w=w.slice(start,n-start)
    n=w.length
  }
  period: for(let p=1;2*p<=n;p++) {
    if(w[p]!==w[0] || n%p)continue
    for(let i=p+1;i<n;i++)if(w[i]!==w[i-p])continue period
    return w.slice(0,p)
  }
  return w
}

// Apply the first shortening Dehn rule, in position / relation / orientation /
// rotation order. Read the rotations in place to avoid allocating a quadratic
// list of rewrite rules. Only a strictly longer-than-half prefix can match.
function shorten(w,R,cycle=false) {
  restart: for(;;) {
    const n=w.length
    for(let i=0;i<n;i++)for(let r=0;r<R.length;r++) {
      const v=R[r], m=v.length, k=(m>>>1)+1
      if(k>(cycle?n:n-i))continue
      for(let d=1;d>=-1;d-=2) {
        rotation: for(let h=d===1?0:m-1;h>=0&&h<m;h+=d) {
          if(d*v[h]!==w[i])continue
          let p=h
          for(let t=1;t<k;t++) {
            p+=d
            if(p===m)p=0
            else if(p<0)p=m-1
            if(d*v[p]!==w[(i+t)%n])continue rotation
          }
          // Substitute the inverse of the unused suffix, then freely reduce.
          const out=cycle?[]:w.slice(0,i)
          p=h
          for(let t=k;t<m;t++) {
            p-=d
            if(p===m)p=0
            else if(p<0)p=m-1
            append(out,-d*v[p])
          }
          for(let t=i+k,end=cycle?n+i:n;t<end;t++)append(out,w[t%n])
          w=cycle?primitive(out):out
          continue restart
        }
      }
    }
    return w
  }
}

function substitute(w,g,z,v) {
  let j=0
  while(j<w.length && w[j]!==g && w[j]!==-g)j++
  if(j===w.length)return w
  const out=w.slice(0,j)
  for(;j<w.length;j++) {
    const x=w[j]
    if(x===g || x===-g) {
      const part=x===g?z:v
      for(let i=0;i<part.length;i++)append(out,part[i])
    } else append(out,x)
  }
  return out
}

function eliminate(A,B,G,R) {
  const count=Array(A.length).fill(0)
  for(;;) {
    // Shortest relation first, then earliest relation, then least generator.
    let at=-1, best=Infinity, id=0
    for(let j=0;j<R.length;j++) {
      const w=R[j]
      if(w.length>=best)continue
      count.fill(0)
      for(let i=0;i<w.length;i++)count[Math.abs(w[i])]++
      for(let i=0;i<G.length;i++)if(count[G[i]]===1) {
        best=w.length
        at=j
        id=i
        break
      }
    }
    if(at>=0) {
      const w=R[at], a=G[id]
      R.splice(at,1)
      G.splice(id,1)
      let h=0
      while(Math.abs(w[h])!==a)h++
      const g=w[h],v=[],z=[]
      for(let i=1;i<w.length;i++)v.push(w[(h+i)%w.length])
      for(let i=v.length-1;i>=0;i--)z.push(-v[i])
      for(let i=1;i<A.length;i++)A[i]=substitute(A[i],g,z,v)
      for(let i=1;i<B.length;i++)B[i]=substitute(B[i],g,z,v)
      let size=0
      for(let i=0;i<R.length;i++) {
        const word=substitute(R[i],g,z,v)
        const reduced=word===R[i]?word:primitive(word)
        if(reduced.length)R[size++]=reduced
      }
      R.length=size
      continue
    }
    let changed=false
    outer: for(let i=0;i<R.length;i++)for(let j=0;j<R.length;j++) {
      if(i===j || R[i].length>R[j].length)continue
      const w=shorten(R[j],[R[i]],true)
      if(w.length<R[j].length) {
        if(w.length)R[j]=w
        else R.splice(j,1)
        changed=true
        break outer
      }
    }
    if(!changed)break
  }
  if(R.length) {
    for(let j=1;j<A.length;j++)A[j]=shorten(A[j],R)
    for(let j=1;j<B.length;j++)B[j]=shorten(B[j],R)
  }
}

// Walk the same forest in the same order as the reference. On a connected,
// ordered list, each edge is read once and no second presentation is built.
function coordinates(n,k,E) {
  const A=[[]], G=[], B=Array(k), R=[]
  for(let i=1;i<n;i++) {
    A.push([i])
    G.push(i)
  }
  B[0]=[]
  let next=n
  function visit(e) {
    let [u,v,p,q]=e
    if(!B[u]) {
      const a=u,b=p
      u=v;v=a;p=q;q=b
    }
    const w=[]
    if(q)w.push(-q)
    if(p)append(w,p)
    for(let j=0;j<B[u].length;j++)append(w,B[u][j])
    if(!B[v])B[v]=w
    else {
      for(let j=B[v].length-1;j>=0;j--)append(w,-B[v][j])
      if(w.length)R.push(primitive(w))
    }
  }
  let i=0
  for(;i<E.length;i++) {
    const e=E[i]
    if(!B[e[0]]&&!B[e[1]])break
    visit(e)
  }
  if(i<E.length) {
    const remaining=E.slice(i)
    while(remaining.length) {
      const j=remaining.findIndex(e=>B[e[0]]||B[e[1]])
      if(j<0)B[remaining[0][0]]=[next++]
      else visit(remaining.splice(j,1)[0])
    }
  }
  for(let i=1;i<k;i++)if(!B[i])B[i]=[next++]
  if(next===n) {
    if(R.length)eliminate(A,B,G,R)
  } else {
    for(let j=n;j<next;j++)G.push(j)
  }
  return {A,B,G,R}
}

function duplicates(words) {
  if(words.length>32)return new Set(words.map(String)).size<words.length
  for(let i=1;i<words.length;i++) {
    const a=words[i]
    candidate:for(let j=0;j<i;j++) {
      const b=words[j]
      if(a.length!==b.length)continue
      for(let h=0;h<a.length;h++)if(a[h]!==b[h])continue candidate
      return true
    }
  }
  return false
}

module.exports={coordinates,duplicates}
