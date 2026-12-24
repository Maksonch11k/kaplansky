'use strict'
const {coordinates,duplicates}=require('../engine/coordinates.cjs')
const {certificate}=require('../engine/group.cjs')
const native=null
function bouquet(n,words){
 const F=[],ends=[]
 let pos=1,offset=0
 for(let k=0;k<words[0];k++){
  const len=words[pos++]
  for(let i=0;i<len;i+=2){
    F.push([i?offset+i/2:0,i+2===len?0:offset+i/2+1,words[pos++],words[pos++]])
  }
  offset+=len/2-1;ends.push(offset)
 }
 const {A,B,G,R}=coordinates(n,offset+1,F)
 if(duplicates(A))return 1
 let prev=0
 for(const end of ends){
  if(duplicates([B[0],...B.slice(prev+1,end+1)]))return 1
  prev=end
 }
 if(G.length<2)return 2
 if(!R.length)return 0
 const rel=R.map(w=>w.map(g=>Math.sign(g)*(G.indexOf(Math.abs(g))+1)))
 if(native){
   const out=new Int32Array(2+R.length+R.reduce((a,w)=>a+w.length,0))
   let u=2
   out[0]=G.length;out[1]=R.length
   for(const w of rel){out[u++]=w.length;out.set(w,u);u+=w.length}
   const x=native.certificate(out)
   if(x>=0)return x
 }
 const x=certificate(G.length,rel)
 return x==='failed'?4:x==='solvable'?2:0
}
let current=null
// Only the selected short cycles participate. Skipping a cycle preserves
// soundness. The cap bounds retained entries, never the number of checks.
function makeCycles(n,m,count=Math.min(5,n-2),api=native){
 if(n>64||n<3||count<1||count>64||!Number.isInteger(count))throw RangeError('solver size')
 const size=n*m,depths=(size>>1)+1
 const other=new Int16Array(size).fill(-1),target=new Int16Array(size).fill(-1),degree=new Uint16Array(m)
 const W=new Int32Array(6),P=new Int32Array(n),rejected=new Uint8Array(depths)
 const rows=Array.from({length:depths},()=>new Uint8Array(n))
 const states=Array(depths)
 const key=n*128+count
 if(!current||current.api!==api||current.key!==key||current.stats.classes+current.stats.tests>200000){
   current={api,key,words:Int32Array.of(0),to:new Map(),stats:{classes:0,tests:0,hits:0,ban:0}}
 }
 const root=states[0]=current,stats=root.stats
 let d=0,pending=null
 function get(i,j,p,q){
   if(rejected[d])return false
   const state=states[d]
   pending=state
   if(!degree[i]||!degree[j])return true
   let a=i*n,b=j*n,l=0
   W[0]=p;W[1]=q
   for(let r=0;r<n;r++){
    if(other[a+r]===j){W[2]=target[a+r];W[3]=r;l=4;break}
   }
   if(!l){
    outer:for(let r=0;r<n;r++){
     const v=other[b+r]
     if(v<0)continue
     for(let s=0;s<n;s++)if(other[a+s]===v){
      W[2]=r;W[3]=target[b+r];W[4]=target[a+s];W[5]=s;l=6;break outer
     }
    }
   }
   if(!l)return true
   // First encounter labels suffice; orientation fixed by the new pair.
   const old=rows[d],next=rows[d+1]
   P.set(old)
   let used=state.used||0,code=1
   for(let h=0;h<l;h++){
     const z=W[h]
     if(!P[z])P[z]=++used
     code=code*65+P[z]
   }
   let dest=state.to.get(code)
   if(dest===undefined){
    const words=new Int32Array(state.words.length+l+1)
    words.set(state.words);words[0]++
    words[state.words.length]=l
    for(let h=0;h<l;h++)words[state.words.length+1+h]=P[W[h]]-1
    if(words[0]<count){
      dest={words,used,to:new Map()}
      stats.classes++
    }else{
      stats.tests++
      const result=api?.bouquet?api.bouquet(n,words):bouquet(n,words)
      dest=(result<0?bouquet(n,words):result)>0?0:1
      if(!dest)stats.ban++
    }
    if(stats.classes+stats.tests<=250000)state.to.set(code,dest)
   }else stats.hits++
   if(dest===0)return false
   if(dest!==1){pending=dest;next.set(P)}
   return true
 }
 function add(i,j,p,q){
  const x=i*n+p,y=j*n+q
  const ok=get(i,j,p,q)
  if(!ok||pending===states[d])rows[d+1].set(rows[d])
  states[d+1]=ok?pending:states[d]
  target[x]=q;target[y]=p;other[x]=j;other[y]=i;degree[i]++;degree[j]++
  rejected[++d]=+!ok
 }
 function remove(i,j,p,q){
  const x=i*n+p,y=j*n+q
  target[x]=target[y]=other[x]=other[y]=-1;degree[i]--;degree[j]--;d--
 }
 return {add,remove,fits:get,bad:()=>!!rejected[d],stats}
}
module.exports={makeCycles,bouquet}

module.exports={bouquet}
