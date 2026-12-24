'use strict'
// Independent exhaustive checks on small hosts. Never use a hash hit as
// truth. The reference enumerates all images of rows and columns.
const {native}=require('../engine/backend.cjs')
const assert=require('node:assert/strict')
const {rule}=require('../transfer/verify.cjs')
const {tester}=require('../engine/proof7.cjs')
const out=new Int32Array(73)
const five=[0,0,1,0,1,0,2,1,0,1,2,0,2,1,2,2,3,1,2,3,1]
const two=[0,0,1,0,1,0,1,1,0]
const three=[0,0,1,0,1,0,1,1,2,0,1,2,0]
const scoped=[3,0,1,0,1,0,1,1,2]
const data=rule=>Array.from({length:(rule.length-1)/4},(_,i)=>rule.slice(4*i+1,4*i+5))
function add(id,rs){
 const a=Int32Array.from(rs.flatMap(r=>[r.length,...r]))
 const size=native.index74(5,id,a)
 assert(size>=0)
 return size
}
const create=(n,m,rs=[])=>{
 const id=native.index74(0,0,Int32Array.of(n,m))
 assert(id>0)
 add(id,rs)
 assert.equal(native.index74(2,id,out),1)
 return id
}
function close(id){
 assert.equal(native.index74(2,0,out),0)
 assert.equal(native.index74(1,id,out),1)
}
function hit(n,m,E,preview=0){
 const size=native.match74(n,m,E.length,preview,Int32Array.from(E.flat()),out)
 assert(size>=0)
 if(size){
   const proof=Array.from(out.slice(0,size))
   assert(rule(proof)&&(!proof[0]||proof[0]===n))
 }
 return !!size
}
function* perm(a){
 if(!a.length)yield []
 for(let i=0;i<a.length;i++){
   for(const p of perm(a.filter((_,k)=>i!==k)))yield [a[i],...p]
 }
}
for(const r of [five,two,three,scoped])assert(rule(r))
for(const [n,m] of [[4,16],[10,10],[12,12],[3,40],[40,40]]){
 const id=create(n,m,[five])
 const E=data(five).map(([a,b,x,y])=>[m-1-b,m-1-a,n-1-y,n-1-x])
 if(n<4){assert(!hit(n,m,data(three)));close(id);continue}
 const noise=Array.from({length:Math.min(19,Math.floor((m-3)*n/2))},(_,j)=>{
   const a=2*Math.floor(j/n)
   return [a,a+1,j%n,(j+1)%n]
 }).filter(([a,b])=>b<m-3)
 let last=0,all=0
 for(const order of perm(E)){
   const prefix=[]
   for(let j=0;j<4;j++){
     prefix.push(order[j])
     prefix.push(...noise.slice(Math.floor(j*noise.length/4),Math.floor((j+1)*noise.length/4)))
   }
   const complete=[...prefix,order[4]]
   assert(!hit(n,m,prefix))
   last+=hit(n,m,complete,1)
   assert(hit(n,m,complete))
   // Backtrack to a different missing premise, then reuse the suffix.
   assert(!hit(n,m,complete.filter((_,j)=>j!==0)))
   assert(hit(n,m,complete))
   assert(!hit(n,m,prefix))
   all++
 }
 assert(last>0&&last<all)
 console.log(n,m,'all five missing positions, all orders',all,'terminal watch',last)
 close(id)
}
let id=create(3,10,[scoped])
assert(hit(3,10,data(scoped)))
close(id)
id=create(4,10,[scoped])
assert(!hit(4,10,data(scoped)))
assert.equal(add(id,[[0,...scoped.slice(1)]]),1)
assert.equal(native.index74(3,id,out),1)
assert(!hit(4,10,data(scoped))) // a syntactically valid but unproved global rule
assert.equal(add(id,[two]),2)
assert(!hit(4,10,data(two)))
assert.equal(native.index74(3,id,out),1)
assert(hit(4,10,data(two)))
assert.equal(add(id,[two]),2)
close(id)
const idx=create(4,16,[five])
const edges=Int32Array.from(data(five).flat()),stats={ruleChecks:0,byRule:0}
const check=tester(4,16,edges,stats,{learning:true,indexed74:true})
assert(check.preview(5)||check(5,false,false,true))
assert.equal(stats.hits74,1)
close(idx)
function reference(n,m,rs){
 const seq=n=>Array.from({length:n},(_,i)=>i)
 const unique=new Map()
 for(const C of perm(seq(m)))for(const R of perm(seq(n)))for(const p of rs){
   if(p[0]&&p[0]!==n)continue
   const map=data(p).map(([a,b,x,y])=>{
     const u=C[a]*n+R[x],v=C[b]*n+R[y]
     return Math.min(u,v)*100+Math.max(u,v)
   }).sort((a,b)=>a-b)
   unique.set(map.join(','),map)
 }
 const all=[...unique.values()]
 return E=>{
   const set=new Set(E.map(([a,b,x,y])=>{
     const u=a*n+x,v=b*n+y
     return Math.min(u,v)*100+Math.max(u,v)
   }))
   return all.some(row=>row.every(x=>set.has(x)))
 }
}
let seed=12345678
function rand(n){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed%n}
for(const rs of [[five],[three,two,five]]){
 id=create(4,5,rs)
 const ref=reference(4,5,rs)
 const edges=[]
 let matches=0
 for(let t=0;t<5000;t++){
   const used=new Set(edges.flatMap(([a,b,x,y])=>[4*a+x,4*b+y]))
   let a=0,b=0
   for(let k=0;k<50;k++){
     a=rand(20);b=rand(20)
     if(!used.has(a)&&!used.has(b)&&(a>>2)!==(b>>2)&&a%4!==b%4)break
     a=b
   }
   if(a===b||rand(8)<2)edges.length=rand(edges.length+1)
   else edges.push([a>>2,b>>2,a%4,b%4])
   const found=ref(edges)
   const early=hit(4,5,edges,1)
   assert(!early||found)
   assert.equal(hit(4,5,edges),found,JSON.stringify(edges))
   matches+=found
 }
 assert(matches>0)
 console.log('exact reference with rollback',rs.length,matches)
 close(id)
}
