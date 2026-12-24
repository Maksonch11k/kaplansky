'use strict'
const lines=[]
const {makeBFS}=require('../engine/bfs.cjs')
const assert=require('node:assert/strict')
function perms(A){return A.length?A.flatMap(i=>perms(A.filter(x=>x!==i)).map(p=>[i,...p])):[[]]}
function profile(n,m,F){
 const f=F.map(e=>e[3]),t=F.map(e=>e[1])
 const marked=f.filter((q,p)=>f[q]!==p||f.filter(s=>s===p).length!==1).length
 const mutual=f.filter((q,p)=>f[q]===p).length
 if(marked*m<3*n)return -1
 const cost=(a,b,c)=>{const u=Array.from(new Set(a));return b*(a.length-u.length)+c*u.filter(k=>a.filter(z=>z===k).length>1).length}
 return n===m?cost(f,2,3)+cost(t,28,6)+58*mutual:cost(f,2,19)+cost(t,14,20)+4*mutual
}
function matchings(cells){
 if(!cells.length)return [[]]
 return cells.slice(1).flatMap(y=>matchings(cells.filter(x=>x!==y&&x!==cells[0])).map(M=>[[cells[0],y],...M]))
}
function run(A,B,r){
 const n=A.length,m=B.length,P=perms(A.map((_,i)=>i))
 const cl=Array.from({length:r},()=>[])
 for(let u=0;u<m;u++)for(let p=0;p<n;p++)cl[(A[p]+B[u])%r].push(u*n+p)
 assert(cl.every(x=>x.length%2===0))
 const groups=cl.map(matchings)
 const M=Array(n*m),cols=Array.from({length:m},(_,j)=>j)
 let top=-1,bestStar=null,bestCode=null,ext=[],total=0
 function order(center,rows){
  const inv=rows.map((_,i)=>rows.indexOf(i)),labels=[center],E=[],code=[]
  function name(col){if(!labels.includes(col))labels.push(col);return labels.indexOf(col)}
  for(let i=0;i<m;i++){
   if(!labels[i]){if(i>0&&i===labels.length)name(cols.find(x=>!labels.includes(x)))}
   for(let p=0;p<n;p++){
    let y=M[labels[i]*n+rows[p]],j=name(y/n|0),q=inv[y%n]
    if(i<j)E.push([i,j,p,q])
    code.push(String.fromCharCode(65+j*n+q))
   }
  }
  return {E,labels,rows,code:code.join('')}
 }
 function visit(h){
  if(h<groups.length){
   for(const g of groups[h]){
    for(const [x,y] of g){M[x]=y;M[y]=x}
    visit(h+1)
   }
   return
  }
  total++
  for(const u of cols){
   const E=A.map((_,p)=>[u,M[u*n+p]/n|0,p,M[u*n+p]%n])
   const v=profile(n,m,E)
   if(v<0||v<top)continue
   if(v>top){top=v;bestCode=null;bestStar=null;ext=[]}
   for(const rows of P){
    const c=order(u,rows),star=c.code.slice(0,n)
    if(bestStar&&star>bestStar)continue
    if(star<bestStar||bestStar===null){bestStar=star;bestCode=null;ext=[]}
    if(bestCode&&c.code>bestCode)continue
    if(bestCode===null||c.code<bestCode){bestCode=c.code;ext=[]}
    ext.push(c)
   }
  }
 }
 visit(0)
 assert(ext.length)
 let checked=0
 for(const {E,labels,rows} of ext){
  const star=E.slice(0,n),rest=E.slice(n)
  for(const tail of [rest,rest.slice().reverse(),rest.slice(1).concat(rest.slice(0,1))]){
   const F=star.concat(tail),buf=Int32Array.from(F.flat()),bfs=makeBFS(n,m,star)
   for(let k=n;k<=F.length;k++){
    if(k>n)bfs.add(...F[k-1])
    assert(bfs.passed())
    for(const norm of [true,false]){
     const w=rows.map(p=>A[p]-(norm?A[rows[0]]:0)).concat(labels.map(j=>B[j]-(norm?B[labels[0]]:0)))
     const arr=Int32Array.from(w.flatMap(x=>[Math.abs(x),...Array(Math.abs(x)).fill(Math.sign(x))]))
     lines.push([n,m,k,...buf.subarray(0,4*k),...arr].join(' '))
     checked++
    }
   }
  }
 }
 console.log({n,m,total,top,retained:ext.length,checked})
}
run([0,1,2,3],[0,1,2,3],4)
run([0,1,2,3],[0,1,2,3,4],5)
run([0,1,2,4],[0,1,2,3,4,5],6)
run([0,1,2,3,6],[0,1,3,4,6,7],9)

const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {execFileSync}=require('node:child_process')
const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-labels-'))
const binary=path.join(tmp,process.platform==='win32'?'labels.exe':'labels')
try{
  execFileSync(process.env.CXX||'g++',['-std=c++17','-O2','-I',path.resolve(__dirname,'../native'),path.join(__dirname,'native/labels.cpp'),'-o',binary],{cwd:tmp,windowsHide:true})
  console.log(execFileSync(binary,[],{input:lines.join('\n')+'\n',encoding:'utf8',windowsHide:true}))
}finally{
  if(fs.existsSync(binary))fs.unlinkSync(binary)
  fs.rmdirSync(tmp)
}
