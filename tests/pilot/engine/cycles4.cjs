'use strict'
const {reject,certificate}=require('./group.cjs')
const {native}=require('./backend.cjs')
const {coordinates,duplicates}=require('./coordinates.cjs')

const cache=[],pairs=[],words=[null],ids=new Map()
function canon(W,permute){
 const len=W.length
 let best=Infinity
 for(let i=0;i<len;i+=2)for(let dir=-1;dir<=1;dir+=2){
    let a=-1,b=-1,c=-1,k=1
    for(let j=0;j<len;j++){
     let p=W[(len+i+dir*j+(dir<0?-1:0))%len]
     if(a<0)a=p
     else if(b<0&&a!==p)b=p
     else if(c<0&&a!==p&&b!==p)c=p
     k=k*4+(permute?p===a?0:p===b?1:p===c?2:3:p)
    }
    if(k<best)best=k
 }
 return best
}
function relation(W){
 const k=canon(W,false)
 let id=ids.get(k)
 if(id)return id
 id=words.length;ids.set(k,id);pairs[id]=null
 words.push(Int32Array.from(W))
 return id
}
const perms=[]
for(let a=0;a<4;a++)for(let b=0;b<4;b++)if(a!==b)for(let c=0;c<4;c++)if(c!==a&&c!==b)perms.push([a,b,c,6-a-b-c])
const remap=[null],cls=[null],best=[null]
function prepare(){
 for(let i=remap.length;i<words.length;i++){
   const w=words[i],arr=new Uint16Array(24)
   let r=i,k=0
   for(let j=0;j<24;j++){
    const P=perms[j]
    const key=canon(w.map(x=>P[x]),false)
    const v=ids.get(key)
    if(!v)throw Error('missing transform')
    arr[j]=v
    if(v<r){r=v;k=j}
   }
   cls[i]=r;best[i]=k;remap[i]=arr
 }
}
const out=new Int32Array(256)
function impossible(a,b){
 if(!a||!b||a===b)return false
 if(cls[a]>cls[b]||cls[a]===cls[b]&&a>b){const t=a;a=b;b=t}
 b=remap[b][best[a]];a=cls[a]
 let row=pairs[a]
 if(!row||row.length<words.length)row=pairs[a]=new Uint8Array(words.length)
 let r=row[b]
 if(r)return r===2
 const x=words[a],y=words[b]
 if(native?.figure){
  const res=native.figure(4,x,y)
  if(res>=0){row[b]=res?2:1;return res>0}
 }
 let F=[],offset=0
 for(const word of [x,y]){
  for(let k=0;k<word.length;k+=2)F.push([k?offset+k/2:0,k+2===word.length?0:offset+k/2+1,word[k],word[k+1]])
  offset+=word.length/2-1
 }
 const L=x.length/2
 const {A,B,G,R}=coordinates(4,offset+1,F)
 r=duplicates(A)||duplicates(B.slice(0,L))||duplicates([B[0],...B.slice(L)])||G.length<2
 if(!r&&R.length){
   const rel=R.map(w=>w.map(g=>Math.sign(g)*(G.indexOf(Math.abs(g))+1)))
   if(native){
    let u=2
    out[0]=G.length;out[1]=R.length
    for(const w of rel){out[u++]=w.length;out.set(w,u);u+=w.length}
    const result=native.certificate(out)
    r=result===-1?!!certificate(G.length,rel):result>0
   }else r=!!certificate(G.length,rel)
 }
 row[b]=r?2:1
 return r
}
function build(L){
 if(cache[L])return cache[L]
 const len=2*L,table=new Uint8Array(4**(len-1)),tags=new Uint16Array(table.length*4)
 const W=new Int8Array(len),memo=new Map()
 function go(d,code){
  if(d===len-1){
   for(let q=0;q<4;q++){
    if(W[0]===q||W[d-1]===q)continue
    W[d]=q
    const shifted=W[0];for(let z=0;z<d;z++)W[z]=W[z+1];W[d]=shifted
    const key=canon(W,true)
    if(!memo.has(key)){
      const F=[]
      for(let k=0;k<L;k++)F.push([k,(k+1)%L,W[2*k],W[2*k+1]])
      memo.set(key,reject(4,L,F,{},{}))
    }
    if(memo.get(key))table[code]|=1<<q
    else tags[4*code+q]=relation(W)
    for(let z=d;z>0;z--)W[z]=W[z-1];W[0]=shifted
   }
   return
  }
  for(let p=0;p<4;p++)if(!d||W[d-1]!==p){W[d]=p;go(d+1,code*4+p)}
 }
 go(0,0)
 return cache[L]={table,tags}
}
function makePaths(m,state,limit=4){
 const {target,other,degree}=state
 let forbidden,cur,prior=0,second=0
 const rows=Array.from({length:4*m},()=>new Uint8Array(m)),labels=rows.map(()=>new Uint16Array(4*m)),tables=[],tags=[],visited=new Uint8Array(m)
 for(let k=2;k<=limit;k++){const a=build(k);tables[k]=a.table;tags[k]=a.tags}
 prepare()
 function walk(i,code,d){
   visited[i]=1
   for(let x=i*4;x<i*4+4;x++){
    const j=other[x]
    if(j<0||visited[j])continue
    const word=16*code+4*(x%4)+target[x]
    if(degree[j]<4){
     forbidden[j]|=tables[d+2][word]
     if(d>=0)for(let q=0;q<4;q++){
      const slot=j*4+q
      if(target[slot]>=0)continue
      const next=tags[d+2][word*4+q]
      if(!next)continue
      if(impossible(next,prior)||impossible(next,second)||impossible(next,cur[slot]))forbidden[j]|=1<<q
      else if(!cur[slot]||next<cur[slot])cur[slot]=next
     }
    }
    if(d+2<limit&&degree[j]>1)walk(j,word,d+1)
   }
   visited[i]=0
 }
 function check(i,p,id,alt){second=alt
  prior=id
  forbidden=rows[4*i+p];forbidden.fill(0)
  cur=labels[4*i+p];cur.fill(0)
  if(degree[i])walk(i,p,0)
  return forbidden
 }
 return {check,labels}
}

// Keep one scan per pivot and parent. A child invalidates only deeper
// scans. State is reconstructed from matching edges alone on replay.
function makeCycles(n,m,limit=4){
 if(n!==4)return {add(){},remove(){},bad(){return false},fits(){return true}}
 if(limit<2||limit>5)throw RangeError('cycle table length')
 const size=4*m,depths=(size>>1)+1
 const target=new Int16Array(size).fill(-1),other=new Int16Array(size).fill(-1),degree=new Uint8Array(m)
 const paths=makePaths(m,{target,other,degree},limit)
 const rejected=new Uint8Array(depths),ids=new Uint16Array(depths),alt=new Uint16Array(depths),pivot=new Int32Array(depths).fill(-1),masks=Array(depths)
 let d=0
 function fits(i,j,p,q){
   if(rejected[d])return false
   if(!degree[i]||!degree[j])return true
   const x=i*4+p
   if(pivot[d]!==x){
     pivot[d]=x
     masks[d]=paths.check(i,p,ids[d],alt[d])
   }
   return !(masks[d][j]>>q&1)
 }
 function add(i,j,p,q){
   const x=i*4+p,y=j*4+q
   let fail=rejected[d],id=ids[d],id2=alt[d]
   if(!fail&&degree[i]&&degree[j]){
    if(pivot[d]!==x){
      pivot[d]=x
      masks[d]=paths.check(i,p,id,alt[d])
    }
    fail=(masks[d][j]>>q)&1
    const c=paths.labels[x][y]
    if(c&&c!==id&&c!==id2) {
     if(!id||c<id){id2=id;id=c}
     else if(!id2||c<id2)id2=c
    }
   }
   target[x]=q;target[y]=p;other[x]=j;other[y]=i;degree[i]++;degree[j]++
   d++
   rejected[d]=fail;ids[d]=id;alt[d]=id2;pivot[d]=-1
 }
 function remove(i,j,p,q){
  const x=i*4+p,y=j*4+q
  target[x]=target[y]=other[x]=other[y]=-1;degree[i]--;degree[j]--;d--
 }
 return {add,remove,fits,bad:()=>!!rejected[d]}
}
module.exports={makeCycles}





