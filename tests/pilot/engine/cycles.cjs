'use strict'
const {reject,certificate}=require('./group.cjs')
const {native}=require('./backend.cjs')
const cache=[],pairs=[],words=[null],ids=new Map()
function canon(W,permute){
 const len=W.length
 let best=Infinity
 for(let i=0;i<len;i+=2)for(let dir=-1;dir<=1;dir+=2){
    let a=-1,b=-1,k=1
    for(let j=0;j<len;j++){
     let p=W[(len+i+dir*j+(dir<0?-1:0))%len]
     if(a<0)a=p
     else if(b<0&&a!==p)b=p
     k=k*3+(permute?p===a?0:p===b?1:2:p)
    }
    if(k<best)best=k
 }
 return best
}
function relation(W){
 const k=canon(W,false)
 let id=ids.get(k)
 if(id)return id
 id=words.length;ids.set(k,id);pairs[id]=new Map()
 const w=[]
 for(let i=0;i<W.length;i++)if(W[i])w.push(i%2?W[i]:-W[i])
 words.push(w)
 return id
}
const out=new Int32Array(64)
function impossible(a,b){
 if(!a||!b||a===b)return false
 if(a>b){const t=a;a=b;b=t}
 const row=pairs[a]
 let r=row.get(b)
 if(r!==undefined)return r
 const x=words[a],y=words[b]
 if(native){
   out[0]=out[1]=2;out[2]=x.length;out.set(x,3);out[3+x.length]=y.length;out.set(y,4+x.length)
   const answer=native.certificate(out)
   r=answer<0?!!certificate(2,[x,y]):answer>0
 }else r=!!certificate(2,[x,y])
 row.set(b,r)
 return r
}
function build(L){
 if(cache[L])return cache[L]
 const len=2*L,table=new Uint8Array(3**(len-1)),tags=new Uint16Array(table.length*3)
 const W=new Int8Array(len),memo=new Map()
 function go(d,code){
  if(d===len-1){
   for(let q=0;q<3;q++){
    if(W[0]===q||W[d-1]===q)continue
    W[d]=q
    const shifted=W[0];for(let z=0;z<d;z++)W[z]=W[z+1];W[d]=shifted
    const key=canon(W,true)
    if(!memo.has(key)){
      const F=[]
      for(let k=0;k<L;k++)F.push([k,(k+1)%L,W[2*k],W[2*k+1]])
      memo.set(key,reject(3,L,F,{},{}))
    }
    if(memo.get(key))table[code]|=1<<q
    else tags[3*code+q]=relation(W)
    for(let z=d;z>0;z--)W[z]=W[z-1];W[0]=shifted
   }
   return
  }
  for(let p=0;p<3;p++)if(!d||W[d-1]!==p){W[d]=p;go(d+1,code*3+p)}
 }
 go(0,0)
 return cache[L]={table,tags}
}
function makePaths(m,state,limit=6){
 const {target,other,degree}=state
 let forbidden,cur,prior=0
 const rows=Array.from({length:3*m},()=>new Uint8Array(m)),labels=rows.map(()=>new Uint16Array(3*m)),tables=[],tags=[],visited=new Uint8Array(m)
 for(let k=2;k<=limit;k++){const a=build(k);tables[k]=a.table;tags[k]=a.tags}
 function walk(i,code,d){
   visited[i]=1
   for(let x=i*3;x<i*3+3;x++){
    const j=other[x]
    if(j<0||visited[j])continue
    const word=9*code+3*(x%3)+target[x]
    if(degree[j]<3){
     forbidden[j]|=tables[d+2][word]
     if(d>=2)for(let q=0;q<3;q++){
      const slot=j*3+q
      if(target[slot]>=0)continue
      const next=tags[d+2][word*3+q]
      if(!next)continue
      if(impossible(next,prior)||impossible(next,cur[slot]))forbidden[j]|=1<<q
      else if(!cur[slot]||next<cur[slot])cur[slot]=next
     }
    }
    if(d+2<limit&&degree[j]>1)walk(j,word,d+1)
   }
   visited[i]=0
 }
 function check(i,p,id){
  prior=id
  forbidden=rows[3*i+p];forbidden.fill(0)
  cur=labels[3*i+p];cur.fill(0)
  if(degree[i])walk(i,p,0)
  return forbidden
 }
 return {check,labels}
}

// Keep one scan per pivot and parent. A child invalidates only deeper
// scans. State is reconstructed from matching edges alone on replay.
function makeCycles(n,m,limit=6){
 if(n!==3)return {add(){},remove(){},bad(){return false},fits(){return true}}
 if(limit<2||limit>7)throw RangeError('cycle table length')
 const size=3*m,depths=(size>>1)+1
 const target=new Int16Array(size).fill(-1),other=new Int16Array(size).fill(-1),degree=new Uint8Array(m)
 const paths=makePaths(m,{target,other,degree},limit)
 const rejected=new Uint8Array(depths),ids=new Uint16Array(depths),pivot=new Int32Array(depths).fill(-1),masks=Array(depths)
 let d=0
 function fits(i,j,p,q){
   if(rejected[d])return false
   if(!degree[i]||!degree[j])return true
   const x=i*3+p
   if(pivot[d]!==x){
     pivot[d]=x
     masks[d]=paths.check(i,p,ids[d])
   }
   return !(masks[d][j]>>q&1)
 }
 function add(i,j,p,q){
   const x=i*3+p,y=j*3+q
   let fail=rejected[d],id=ids[d]
   if(!fail&&degree[i]&&degree[j]){
    if(pivot[d]!==x){
      pivot[d]=x
      masks[d]=paths.check(i,p,id)
    }
    fail=(masks[d][j]>>q)&1
    id=id||paths.labels[x][y]
   }
   target[x]=q;target[y]=p;other[x]=j;other[y]=i;degree[i]++;degree[j]++
   d++
   rejected[d]=fail;ids[d]=id;pivot[d]=-1
 }
 function remove(i,j,p,q){
  const x=i*3+p,y=j*3+q
  target[x]=target[y]=other[x]=other[y]=-1;degree[i]--;degree[j]--;d--
 }
 return {add,remove,fits,bad:()=>!!rejected[d]}
}
module.exports={makeCycles}

