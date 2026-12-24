'use strict'
// Use the independently implemented JS word algebra as the oracle.
// Read the private helpers in memory without changing the shipped engine.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {execFileSync}=require('node:child_process')
const assert=require('node:assert/strict')
const text=fs.readFileSync(require.resolve('../engine/coordinates.cjs'),'utf8')
const {append,primitive,eliminate,duplicates,coordinates}=Function('module',text+'\nreturn {append,primitive,eliminate,duplicates,coordinates}')({})
function dense({A,B,G,R}){
  if(duplicates(A)||duplicates(B)||G.length<2)return null
  const pack=a=>a.map(w=>w.map(x=>Math.sign(x)*(G.indexOf(Math.abs(x))+1)))
  const out={A:pack(A),B:pack(B),R:pack(R),r:G.length}
  assert(![...out.A,...out.B,...out.R].flat().includes(0))
  return out
}
function extend(b,[i,j,p,q]){
  const A=b.A.slice(),B=b.B.slice(),R=b.R.slice(),w=[]
  function inverse(a){for(let i=a.length;i;)append(w,-a[--i])}
  inverse(A[q])
  for(const x of A[p])append(w,x)
  for(const x of B[i])append(w,x)
  if(j===B.length){
    B.push(w)
    return duplicates(B)?null:{...b,B,skip:true}
  }
  inverse(B[j])
  const t=primitive(w)
  if(!t.length)return {...b,skip:true}
  if(b.r===2&&t.length<=4)return null
  R.push(t)
  const G=Array.from({length:b.r},(_,i)=>i+1)
  eliminate(A,B,G,R)
  return dense({A,B,G,R})
}
function fits(b){
  const words=[...b.A,...b.B,...b.R]
  return words.length<=128 && words.reduce((n,w)=>n+w.length,0)<=1024
}
let seed=917363
const random=n=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)>>>8)%n
const lines=[],cases=[]
for(let iter=0;iter<1200;iter++){
  const n=3+random(10),E=[]
  let k=1
  for(let p=0;p<n;p++){
    let q=(p+1+random(n-1))%n
    const j=k===1||random(3)?k++:1+random(k-1)
    E.push([0,j,p,q])
  }
  let b=dense(coordinates(n,k,E))
  if(!b||!fits(b))continue
  const steps=[]
  cases.push(b)
  for(let s=0;s<32;s++){
    const p=random(n),edge=[random(b.B.length),random(b.B.length+(s%3===0?2:0)),p,(p+1+random(n-1))%n]
    edge[1]=Math.min(b.B.length,edge[1])
    if(edge[0]===edge[1])edge[1]=b.B.length
    const x=extend(b,edge)
    steps.push(edge)
    cases.push(x)
    if(x&&!fits(x))break  // oversized snapshot requests the full path
    if(x)b=x
  }
  lines.push([n,k,E.length,...E.flat(),steps.length,...steps.flat()].join(' '))
}
const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-basis-'))
const binary=path.join(tmp,process.platform==='win32'?'oracle.exe':'oracle')
try{
  execFileSync(process.env.CXX||'g++',['-std=c++17','-O2','-I',path.resolve(__dirname,'../native'),path.join(__dirname,'native/extend.cpp'),'-o',binary],{cwd:tmp,windowsHide:true})
  const data=execFileSync(binary,[],{input:lines.join('\n')+'\n',encoding:'utf8',windowsHide:true,maxBuffer:160000000}).trim().split(/\r?\n/)
  assert.equal(data.length,cases.length)
  let live=0,oversized=0
  for(let i=0;i<cases.length;i++){
    const b=cases[i],numbers=data[i].split(' ').map(Number)
    if(!b){assert([1,2].includes(numbers[0]),JSON.stringify([i,numbers]));continue}
    if(!fits(b)){assert.deepEqual(numbers,[b.R.length&&!b.skip?3:0,0]);oversized++;continue}
    const expected=[b.R.length&&!b.skip?3:0,b.r,...[...b.A,...b.B,...b.R].flatMap(w=>[w.length,...w])]
    assert.deepEqual(numbers,expected,'coordinate mismatch at '+i)
    live++
  }
  console.log(cases.length,'coordinate tests matched JS,',live,'survivors including all words,',oversized,'fallbacks')
}finally{
  if(fs.existsSync(binary))fs.unlinkSync(binary)
  fs.rmdirSync(tmp)
}
