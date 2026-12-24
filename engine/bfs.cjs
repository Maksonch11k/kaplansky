'use strict'
// Compare rooted partial matchings, expanding each root by first-discovery
// column labels. Only the canonical star's stabilizer and its exact copies
// can compete; arbitrary other roots are left to the static ranking.
function makeBFS(n,m,E){
 if(n>8||m>1024)return {add(){},remove(){},passed(){return true}}
 if(E.length!==n)throw Error('star required')
 const pair=new Int32Array(n*m).fill(-1),d=new Uint16Array(m),maps=Array(m)
 const many=new Set()
 const f=new Int16Array(n),color=new Int16Array(n)
 let width=1
 for(const [i,j,p,q] of E){
  if(i||j>width)throw Error('expected contiguous star labels')
  if(j===width)width++
  f[p]=q;color[p]=j
 }
 // Row maps are from canonical row labels to actual labels.
 function find(x){
  const row=new Int16Array(n).fill(-1),used=new Int16Array(n).fill(-1)
  const col=new Int16Array(width).fill(-1),seen=new Int16Array(m).fill(-1)
  col[0]=x;seen[x]=0
  const ans=[]
  function go(p){
   if(ans.length>=128)return // dropping comparisons is safe
   if(p===n){
    if(x||row.some((r,i)=>r!==i))ans.push([row.slice(),used.slice(),col.slice()])
    return
   }
   const q=f[p],j=color[p]
   for(let r=0;r<n;r++){
    if(row[p]!==-1?row[p]!==r:used[r]!==-1)continue
    const to=pair[x*n+r],v=to/n|0,s=to%n
    if(col[j]!==-1?col[j]!==v:seen[v]!==-1)continue
    if(row[q]!==-1?row[q]!==s:used[s]!==-1)continue
    const a=row[p]<0,b=row[q]<0,c=col[j]<0
    row[p]=r;row[q]=s;used[r]=p;used[s]=q;col[j]=v;seen[v]=j
    go(p+1)
    if(a)row[p]=used[r]=-1
    if(b)row[q]=used[s]=-1
    if(c)col[j]=seen[v]=-1
   }
  }
  go(0);return ans
 }
 function add(i,j,p,q){
  pair[i*n+p]=j*n+q;pair[j*n+q]=i*n+p
  if(++d[i]===n&&(maps[i]=find(i)).length)many.add(i)
  if(++d[j]===n&&(maps[j]=find(j)).length)many.add(j)
 }
 function remove(i,j,p,q){
  if(d[i]--===n)many.delete(i)
  if(d[j]--===n)many.delete(j)
  pair[i*n+p]=pair[j*n+q]=-1
 }
 for(const e of E)add(...e)
 const col=new Int16Array(m),seen=new Int16Array(m)
 // Renumber even the original matching: search pivots may differ from
 // the traversal used to define the canonical comparison.
 const code=new Int32Array(n*m)
 function prefix(){
  seen.fill(-1)
  for(let k=0;k<width;k++)seen[k]=col[k]=k
  let size=width
  for(let u=1;u<size;u++)for(let p=0;p<n;p++){
   const to=pair[col[u]*n+p]
   if(to<0)return u*n+p
   const c=to/n|0
   if(seen[c]<0){col[size]=c;seen[c]=size++}
   code[u*n+p]=seen[c]*n+to%n
  }
  return size*n
 }
 function wins(limit,row,rev,start){
  seen.fill(-1);col.set(start)
  for(let k=0;k<width;k++)seen[col[k]]=k
  let size=width
  for(let u=1;u<size;u++)for(let p=0;p<n;p++){
   if(u*n+p===limit)return false
   const a=code[u*n+p],b=pair[col[u]*n+row[p]]
   if(a<0||b<0)return false
   const c=b/n|0
   if(seen[c]<0){col[size]=c;seen[c]=size++}
   const value=seen[c]*n+rev[b%n]
   if(a!==value)return value<a
  }
  return false
 }
 function passed(){
  if(!many.size)return true
  const limit=prefix()
  for(const x of many)for(const map of maps[x])if(wins(limit,...map))return false
  return true
 }
 return {add,remove,passed}
}
module.exports={makeBFS}

