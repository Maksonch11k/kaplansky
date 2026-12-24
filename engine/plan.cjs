'use strict'
// The default is identical for the desktop, workers and standalone page.
const denseEnabled=typeof process!=='undefined'&&!!process.versions?.node&&
  process.env.KAP_DENSE67!=='0'&&!!require('./backend.cjs').native?.dense67
const desktop=typeof process!=='undefined'&&!!process.versions?.node
const legacyMode=desktop&&process.env.KAP_TREE7==='0'
const modern=!desktop||!['0','1'].includes(process.env.KAP_TREE7)
const lazyDense=(n,m)=>modern&&denseEnabled&&n===10&&m===10&&process.env.KAP_FRONTIER!=='1'
const frontier=(n,m)=>modern&&n>=3&&m>=3&&n*m%2===0&&!lazyDense(n,m)
const hierarchy=(n,m)=>!modern&&n>=3&&m>=3&&n*m%2===0&&
  (!legacyMode||Math.max(n,m)>512||n*m>16384)
const dense=(n,m)=>frontier(n,m)||hierarchy(n,m)||denseEnabled&&n===10&&m===10
const roots=require('./roots.cjs')
const {counts:legacy}=require('./counts.cjs')

// A star consists of a map f and a partition of its arrows by target
// column. After choosing f up to conjugacy, divide by its centralizer.
function symmetries(f,budget=Infinity,privateRows=null) {
  const n=f.length, perm=new Int16Array(n).fill(-1), used=new Uint8Array(n)
  const indeg=new Uint8Array(n), out=[]
  for(const q of f)indeg[q]++
  // Private sibling leaves are interchangeable after renaming colours.
  // Choose increasing images inside each such group. This option is only
  // used in the search for a smaller start, never for orbit sizes.
  const prev=new Int16Array(n).fill(-1),last=new Int16Array(n).fill(-1)
  const pred=Array.from({length:n},()=>[])
  for(let i=0;i<n;i++){
    const q=f[i]
    if(i<q)pred[q].push(i)
    if(privateRows?.[i]&&!indeg[i]){
      prev[i]=last[q];last[q]=i
    }
  }
  function go(p) {
    if(--budget<0)return
    if(p===n){out.push(perm.slice());return}
    for(let r=0;r<n;r++){
      if(used[r]||indeg[p]!==indeg[r]||(prev[r]>=0&&!used[prev[r]]))continue
      if(perm[f[p]]>=0&&perm[f[p]]!==f[r])continue
      let good=true
      for(const k of pred[p])if(f[perm[k]]!==r){good=false;break}
      if(!good)continue
      used[r]=1;perm[p]=r;go(p+1);perm[p]=-1;used[r]=0
      if(budget<=0)return
    }
  }
  go(0)
  return out
}
function colorCode(E,perm,labels) {
  labels.fill(0)
  let code=0,count=0
  for(let i=0;i<E.length;i++) {
    const j=E[perm[i]][1]
    if(!labels[j])labels[j]=++count
    code=code*E.length+labels[j]-1
  }
  return code
}
let cached
function catalogue(n,m){
  if(cached&&cached.n===n&&cached.m===m)return cached
  const info=legacy(n,m)
  if(n>8)return {n,m,info}
  const old=roots.inventory(n,m)
  if(info.chosen!==old.chosen||info.ordered!==old.ordered)throw Error('Invalid labelled catalogue')
  const labels=new Uint8Array(n+1), entries=new Uint32Array(3*Number(old.chosen));let length=0
  let last=null,aut,weight=0n
  roots.enumerateRange(n,m,0,old.chosen,(E,w)=>{
    if(!last||E.some((e,i)=>e[3]!==last[i])){
      last=E.map(e=>e[3]);aut=symmetries(last)
    }
    const key=colorCode(E,aut[0],labels)
    let stab=1
    for(let j=1;j<aut.length;j++) {
      const t=colorCode(E,aut[j],labels)
      if(t<key)return
      if(t===key)stab++
    }
    const orbit=w*BigInt(aut.length/stab)
    weight+=orbit
    let arrows=0;for(let i=0;i<n;i++)arrows=arrows*n+E[i][3]
    const at=3*length++
    entries[at]=arrows;entries[at+1]=key;entries[at+2]=Number(orbit)
  })
  if(String(weight)!==old.ordered)throw Error('Invalid coloured orbit sum')
  cached={n,m,entries,info:{...info,unreduced:old.chosen,chosen:String(length)}}
  return cached
}
function counts(n,m){if(dense(n,m))return inventory(n,m);return {...catalogue(n,m).info}}
function inventory(n,m) {
  if(frontier(n,m))return require('./frontier72.cjs').inventory(n,m)
  if(hierarchy(n,m))return require('./hierarchy7.cjs').inventory(n,m)
  if(dense(n,m))return require('./dense67.cjs').inventory()
  return n>8?roots.inventory(n,m):{...roots.inventory(n,m),...counts(n,m)}
}
function index(x){
  if((typeof x==='bigint'&&x>=0n)||(typeof x==='string'&&/^\d+$/.test(x))||
     (Number.isSafeInteger(x)&&x>=0))return BigInt(x)
  throw RangeError('Invalid range')
}
function enumerateRange(n,m,first,count,visit){
  if(frontier(n,m))return require('./frontier72.cjs').enumerate(n,m,Number(index(first)),Number(index(count)),visit)
  if(hierarchy(n,m))return require('./hierarchy7.cjs').enumerate(n,m,Number(index(first)),Number(index(count)),visit)
  if(dense(n,m))return require('./dense67.cjs').enumerate(Number(index(first)),Number(index(count)),visit)
  if(n>8)return roots.enumerateRange(n,m,first,count,visit)
  const {entries,info}=catalogue(n,m)
  const a=index(first), b=a+index(count)
  let seen=0
  for(let i=Number(a);i<Number(info.chosen)&&i<Number(b);i++) {
    const at=3*i,E=new Array(n),orbit=BigInt(entries[at+2])
    let x=entries[at],y=entries[at+1]
    for(let p=n-1;p>=0;p--){E[p]=[0,y%n+1,p,x%n];x=Math.floor(x/n);y=Math.floor(y/n)}
    seen++
    if(visit(E,orbit)===false)break
  }
  return seen
}
function generate(n,m,visit) {
  if(n>8&&!dense(n,m))return roots.generate(n,m,visit)
  const info=inventory(n,m)
  enumerateRange(n,m,0,info.chosen,visit)
  return {count:info.types,total:info.tree7?null:BigInt(info.maps),chosen:info.retained}
}
module.exports={frontier,lazyDense,hierarchy,denseEnabled,dense,generate,inventory,enumerateRange,counts,symmetries}
