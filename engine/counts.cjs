'use strict'
// Count first columns without enumerating any maps. Unlike catalogue(),
// work is polynomial in n (including bit lengths). Use n<=m orientation.
// See COUNTS_RU.md for the labelled formula and weighted cycle-index proof.
const {dimensions,elementary}=require('./roots.cjs')

function exact(a,b) {
  const B=BigInt(b)
  if(a<0n || a%B!==0n)throw Error('Non-integral combinatorial count')
  return a/B
}
function falling(x,d) {
  let a=1n
  for(let i=0;i<d;i++)a*=BigInt(x-i)
  return a
}
function phi(n) {
  const v=Array.from({length:n+1},(_,i)=>i)
  for(let p=2;p<=n;p++)if(v[p]===p) {
    for(let i=p;i<=n;i+=p)v[i]-=v[i]/p
  }
  return v
}
const poly=d=>Array(d+1).fill(0n)

// Coefficients by powers of the WEIGHT of each individual unlabelled tree.
// The j-th power sum at size s only needs to be stored for j*s<=n.
function unlabelled(n,x,totient) {
  const T=[],Bpow=[],D=poly(n)
  const X=BigInt(x)
  for(let j=n;j>=1;j--) {
    const limit=Math.floor(n/j), J=BigInt(j)
    const t=T[j]=poly(limit)
    const b=poly(limit)
    const degree=Math.min(x,limit-1)
    const M=Array.from({length:degree+1},()=>poly(limit-1))
    M[0][0]=1n
    const a=poly(degree), c=poly(degree)
    for(let d=0;d<=degree;d++) {
      a[d]=falling(x,d)**J
      c[d]=falling(x-1,d)**J
    }
    t[1]=b[1]=1n
    // Remove the unique one-vertex tree from the multiset. Its weight
    // is one at every power. M now contains only children of size >= 2.
    // Reinserting leaves is a single diagonal prefix sum, below.
    const all=poly(degree)
    all[0]=1n
    for(let s=1;s<limit;s++) {
      for(let d=1;d<=degree && 2*d<=s;d++) {
        let v=0n
        for(let l=1;l<=d;l++) {
          const u=T[j*l], prev=M[d-l], top=s-2*(d-l)
          for(let i=2;i*l<=top;i++)v+=u[i]*prev[s-l*i]
        }
        M[d][s]=exact(v,d)
      }
      // all[d,s] = M[d,s] + all[d-1,s-1]. Descend in d so the
      // previous size is still available when a leaf is reinserted.
      for(let d=Math.min(degree,s);d>=1;d--){
        const count=all[d]=M[d][s]+all[d-1]
        t[s+1]+=a[d]*count
        b[s+1]+=c[d]*count
      }
      all[0]=0n
    }
    // b weights a tree rooted on a cycle. One of the x colours is already
    // reserved for the incoming cycle edge. Compute b(z)^h by convolution.
    const powers=Bpow[j]=[]
    powers[1]=b
    for(let h=2;h<=limit;h++) {
      const row=powers[h]=poly(limit),prev=powers[h-1]
      for(let s=h;s<=limit;s++) {
        let v=0n
        for(let i=1;i<=s-h+1;i++)v+=b[i]*prev[s-i]
        row[s]=v
      }
    }
    // Necklaces of k blocks under rotations. The independent cycle-edge
    // choices contribute x^k - x, irrespective of attached child trees.
    for(let k=2;k<=limit;k++) {
      const colors=(X**BigInt(k)-X)**J
      const necklace=poly(limit)
      for(let l=1;l<=k;l++)if(k%l===0) {
        const row=Bpow[j*l][k/l], mult=BigInt(totient[l])
        for(let s=k;s<=limit;s+=l)necklace[s]+=mult*row[s/l]
      }
      for(let s=k;s<=limit;s++) {
        // D[z] is the coefficient of z F'(z)/F(z) at this size.
        D[j*s]+=BigInt(s)*colors*exact(necklace[s],k)
      }
    }
  }
  const F=poly(n)
  F[0]=1n
  for(let s=1;s<=n;s++) {
    let v=0n
    for(let i=2;i<=s;i++)v+=D[i]*F[s-i]
    F[s]=exact(v,s)
  }
  return F[n]
}

// Triangular inversion for deleting the names of the exterior columns.
// At x labelled colours, each anonymous partition with b colours has
// exactly (x)_b possible injections into the available palette.
function forget(values) {
  const a=poly(values.length-1)
  let sum=0n
  for(let x=1;x<values.length;x++) {
    let z=values[x], factor=1n
    for(let b=1;b<x;b++) {
      factor*=BigInt(x-b+1)
      z-=factor*a[b]
    }
    a[x]=exact(z,factor)
    sum+=a[x]
  }
  return String(sum)
}

function counts(n,m) {
  dimensions(n,m)
  if(n>m)throw RangeError('counts requires n <= m')
  if(elementary(n,m))return {chosen:'0',ordered:'0',raw:'0',compressed:'0'}
  const totient=phi(n),max=Math.min(n,m-1),pairs=Math.floor(n/2)
  const raw=poly(max), compressed=poly(max), chosen=poly(max), ordered=poly(max)
  // 2r!/(2^r r!) row labellings of a union of r directed 2-cycles.
  let matching=1n
  for(let i=1;i<=pairs;i++)matching*=BigInt(2*i-1)
  for(let x=2;x<=max;x++) {
    const labelled=raw[x]=falling(x*(n-1),n)
    const maps=compressed[x]=unlabelled(n,x,totient)
    let weight=BigInt(x*(x-1))**BigInt(pairs),orbit=matching
    if(n%2) {
      // One extra leaf, arriving at a vertex of the matching.
      weight*=2*m<3*n?BigInt(x-1):0n
      orbit*=BigInt(n*(n-1))
    }
    chosen[x]=maps-weight
    ordered[x]=labelled-orbit*weight
  }
  return {chosen:forget(chosen),ordered:forget(ordered),raw:forget(raw),compressed:forget(compressed)}
}

module.exports={counts}
