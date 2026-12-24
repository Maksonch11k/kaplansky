'use strict'
const {ok}=require('./distinct.cjs'),{merged}=require('./merge.cjs')
const {runPlans}=require('./run.cjs')
function* plans(P,m){
 // Complete list of blocks in any putative annihilator. Gaps larger
 // than deg P split the original sum and its convolution independently.
 const w=P.at(-1),list=Array.from({length:m+1},()=>[])
 function rec(z,y){
  let s=z.length,v=y.size
  if(v<=m-6)list[s].push({z,v:[...y].sort((a,b)=>a-b),hi:z.at(-1)+w+1})
  if(s>=m-3)return
  for(let i=1;i<=w;i++){
    let b=z.at(-1)+i
    if([...y].filter(k=>k<b).length+1>m-6)break
    let h=new Set(y)
    for(let k of P)if(!h.delete(b+k))h.add(b+k)
    rec(z.concat(b),h)
  }
 }
 rec([0],new Set(P))
 const path=[]
 function* multi(s,v,d=1,lo=0){
  if(!s){if(!v&&path.length>=4)yield path.slice();return}
  if(v<2)return
  let left=Math.max(1,4-path.length)
  for(let w=d;w<=Math.floor(s/left);w++){
   if(w<s&&v<4)continue
   const ar=list[w]
   for(let j=w===d?lo:0;j<ar.length;j++){
    const b=ar[j],r=v-b.v.length
    if(r<2*(left-1)||(w<s?r<2:r))continue
    path.push(b)
    yield*multi(s-w,r,w,j)
    path.pop()
   }
  }
 }
 yield*multi(m,m)
}
function test(p){
 if(p.length>7)return true
 if(ok(p))return true
 if(p.length===4)return false
 const M=Math.max(...p.map(a=>a.hi))
 if(M>=32||p.length>=8)return true
 if(unbounded(p))return true
 for(let d=2;d<=2*M+1;d++)if(merged(p,d))return true
 return false
}
// For d>2M or D=0 a pair of one-block cosets cannot have opposite
// arrows. Account for all possible partitions into h singleton cosets
// and g larger cosets, allowing arbitrary offsets inside the latter.
function unbounded(p){
 const b=p.length
 for(let r=4;r<b;r++)for(let g=1;g<=b-r;g++){
   const h=r-g
   for(let mask=1;mask<(1<<b);mask++){
     const a=p.filter((_,k)=>mask>>k&1)
     if(a.length!==h)continue
     if(a.some(t=>t.z.length>=r||t.v.length>=r||t.z.length+t.v.length>r-1+g))continue
     const hi=Math.floor(h*(h-1)/2)
     const need=x=>a.reduce((s,t)=>s+Math.max(0,t[x].length-g),0)
     const have=x=>a.reduce((s,t)=>s+t[x].length-Math.max(0,t.z.length+t.v.length-r+1),0)
     if(Math.max(need('v'),need('z'))<=Math.min(have('v'),have('z'),hi))return true
   }
 }
 return false
}
const fs=require('node:fs'),path=require('node:path')
const assert=require('node:assert/strict')
function gcd(a,b){return b?gcd(b,a%b):a}
function* shapes(max){
 for(let d=2;d<=max;d++)for(let code=1+(1<<d);code<(2<<d);code+=2){
    let flip=0,P=[]
    for(let i=0;i<=d;i++){
       const bit=code>>i&1
       flip=2*flip+bit
       if(bit)P.push(i)
    }
    if(flip<code||P.reduce(gcd,0)!==1)continue
    yield {P,code}
 }
}
function prove(P,m){
 if(!Number.isInteger(m)||m<8||2*m>=32)throw Error('Direction masks need 2m < 32')
 const z=runPlans(P.join(','),m,220000,plans(P,m),test)
 delete z.ms
 return z
}
// A bound for each normalized polynomial, never for a diagram or
// a start. Lower weights come from SUPPORT_RU and augmentation.
function generate(){
 const rows=[],log=[]
 for(const {P,code} of shapes(5)){
   const n=P.length+1, lower=n===3?19:n===4?14:Math.max(3,16-n)
   let m=lower
   for(;m<16;m++){
     if((m&n&1)!==0)continue
     if(P.at(-1)**(m-4)>524288)break
     const z=prove(P,m)
     console.log(code,z.L,m,z.plans,z.port,z.tests,z.open,z.done)
     if(!z.done||z.open)break
     log.push(z)
   }
   if(m>lower)rows.push([code,m])
 }
 const header='// Generated with proofs/group/polynomial.cjs. Bit mask of P, minimum support.\n#pragma once\nnamespace kap {\ninline constexpr int polynomialBounds[][2]={\n'+rows.map(([p,m])=>'    {'+p+','+m+'},').join('\n')+'\n};\n}\n'
 return {log,header}
}
module.exports={generate,shapes,plans,prove,test,unbounded}
if(require.main===module){
 const {log,header}=generate()
 const files=[[path.join(__dirname,'polynomial.jsonl'),log.map(x=>JSON.stringify(x)+'\n').join('')],
              [path.join(__dirname,'../../native/polynomial_data.hpp'),header]]
 for(const [p,s] of files){
   if(process.argv.includes('--write'))fs.writeFileSync(p,s)
   else assert.equal(fs.readFileSync(p,'utf8').replace(/\r/g,''),s)
 }
}
