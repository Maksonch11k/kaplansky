'use strict'
const assert = require('node:assert/strict')
const root = require('node:fs').existsSync(__dirname+'/../../engine/group.cjs') ? './' : '../../dense_6x10/general_turbo63_release/proofs/group/'
const {certificate} = require(root+'../../engine/group.cjs')
const cache = new Map()
const T = n => Array(Math.abs(n)).fill(Math.sign(n))
const inv = w => w.slice().reverse().map(x=>-x)
function reduce(w){
 let t=[]
 for(let a of w)if(t.at(-1)===-a)t.pop();else t.push(a)
 while(t.length&&t[0]===-t.at(-1))t=t.slice(1,-1)
 for(let i=1;i<=t.length/2;i++)if(!(t.length%i)&&t.every((x,j)=>x===t[j%i]))return t.slice(0,i)
 return t
}
function reject(E,sign,d,stats){
 stats.go++
 let R=[],Y=[]
 for(let [i] of E)if(!Y[i]){
   Y[i]=[]
   let change=true
   while(change){
    change=false
    for(let [a,b,w] of E){
      if(Y[a]&&!Y[b]){Y[b]=w.concat(Y[a]);change=true}
      if(Y[b]&&!Y[a]){Y[a]=inv(w).concat(Y[b]);change=true}
    }
   }
 }
 for(let [a,b,w] of E){
   let r=reduce(w.concat(Y[a],inv(Y[b])))
   if(r.length)R.push(r)
 }
 if(!R.length)return false
 if(d)R.push([2,...T(d),-2,...T(-sign*d)])
 let key=R.join(';')
 if(cache.has(key))return cache.get(key)
 stats.calls++
 let res=!!certificate(2,R)
 cache.set(key,res)
 return res
}

// A label packs its block index and its exponent relative to that block.
const block = x => Math.floor(x/1024)
const local = x => x%1024
function test(p,d,stats,simple=false){
 const n=p.length
 const A=[], B=[]
 const minR=1+Math.max(...p.flatMap(x=>[x.z,x.v].map(S=>new Set(S.map(y=>y%d)).size)))
 if(minR>n)return
 const coset=Array(n)
 function add(i,j,h){
   coset[i]=j
   for(let [m,S] of [[A[j],p[i].z],[B[j],p[i].v]])for(let x of S){
     assert(x>=0&&x<1024)
     const k=(x+h)%d
     if(!m.has(k))m.set(k,[])
     m.get(k).push(x+1024*i)
   }
 }
 function place(i){
   if(A.length+n-i<Math.max(minR,4))return
   if(i===n){
     if(A.some((a,j)=>Math.max(a.size,B[j].size)>=A.length))return
     if(A.every((a,j)=>a.size+B[j].size<A.length)){match(-1,1);match(-1,-1)}
     if(d>2)for(let c=0;c<d;c++)match(c,1)
     return
   }
   for(let j=0;j<A.length;j++){
     let a=A[j],b=B[j]
     for(let h=0;h<d;h++){
       A[j]=new Map(Array.from(a,([k,v])=>[k,v.slice()]))
       B[j]=new Map(Array.from(b,([k,v])=>[k,v.slice()]))
       add(i,j,h)
       if(Math.max(A[j].size,B[j].size)<A.length+n-i-1)place(i+1)
     }
     A[j]=a;B[j]=b
   }
   A.push(new Map());B.push(new Map())
   add(i,A.length-1,0);place(i+1)
   A.pop();B.pop()
 }
 const one=S=>S.length>0&&block(S[0])===block(S.at(-1))
 function match(c,sign){
   const P=[],deg=[]
   for(let i=0;i<A.length;i++){
     let seen=new Set(),beg=P.length
     for(let [k,u] of A[i]){
       let h=(k+c)%d,v=c<0?[]:B[i].get(h)||[]
       if(v.length)seen.add(h)
       let s=one(u)&&one(v)&&block(u[0])===block(v[0])?u[0]-v[0]:null
       P.push({i,u,v,s})
     }
     for(let [h,v] of B[i])if(!seen.has(h))P.push({i,u:[],v,s:null})
     if(P.length-beg<2||P.length-beg>=A.length)return
     deg.push(P.length-beg)
   }
   if(P.length%2)return
   function comp(X,Y){
     if(X.length!==Y.length)return false
     if(!one(X)||!one(Y))return true
     return X.every((x,j)=>x-X[0]===(sign===1?Y[j]-Y[0]:Y.at(-1)-Y.at(-1-j)))
   }
   const opts=P.map(a=>P.filter(b=>a.i!==b.i&&!(deg[a.i]===2&&deg[b.i]===2)&&
     (a.s===null||b.s===null||(a.s-b.s)%(2*d)!==0)&&comp(a.u,b.v)&&comp(a.v,b.u)))
   const chosen=new Set(),adj=Array(A.length).fill(0),edges=[]
   function go(sum){
     if(chosen.size===P.length){
       stats.matches++
       verifyOrders()
       return
     }
     let a,optsA
     for(let [k,x] of P.entries())if(!chosen.has(x)){
       const list=opts[k].filter(y=>!chosen.has(y)&&!(adj[x.i]&(1<<y.i))&&
          (sum===null||x.s===null||y.s===null||x.s+y.s===sum))
       if(!list.length)return
       if(!a||list.length<optsA.length){a=x;optsA=list}
     }
     chosen.add(a)
     for(let b of optsA){
       chosen.add(b);adj[a.i]|=1<<b.i;adj[b.i]|=1<<a.i
       edges.push([a,b])
       if(A.length<n||!reject(equations(Array(n).fill(0)),sign,simple?0:d,stats))
         go(a.s===null||b.s===null?sum:a.s+b.s)
       edges.pop()
       chosen.delete(b);adj[a.i]^=1<<b.i;adj[b.i]^=1<<a.i
     }
     chosen.delete(a)
   }
   function equations(rank){
     const E=[]
     const order=(x,y)=>rank[block(x)]-rank[block(y)]||local(x)-local(y)
     for(let [a,b] of edges)for(let [x,y] of [[a,b],[b,a]]){
       let U=x.u.slice().sort(order),V=y.v.slice().sort(order)
       if(sign===-1)V.reverse()
       for(let k=0;k<U.length;k++){
         let u=U[k],v=V[k]
         E.push([block(u),block(v),[...T(-local(v)),2,...T(local(u))]])
       }
     }
     return E
   }
   function verifyOrders(){
     // For each coset enumerate all possible orders of its disjoint blocks.
     const rank=Array(n)
     function visit(j){
       if(j===A.length){
         assert(reject(equations(rank),sign,simple?0:d,stats),'unresolved pairing')
         stats.lifts++
         return
       }
       const ids=coset.flatMap((c,i)=>c===j?[i]:[])
       function permute(k){
         if(k===ids.length){visit(j+1);return}
         for(let i of ids)if(rank[i]===undefined){
           rank[i]=k;permute(k+1);rank[i]=undefined
         }
       }
       permute(0)
     }
     visit(0)
   }
   go(null)
 }
 if(simple){
   // Block graph for d>2M or D=0: every individual label has its own direction.
   assert(p.every(a=>a.z.length+a.v.length<n))
   for(let i=0;i<n;i++){A.push(new Map());B.push(new Map());add(i,i,0)}
   match(-1,1)
 }else place(0)
}

function key(p){
 return p.map(a=>[a.w,a.hi,a.z.join('.'),a.v.join('.')].join(':')).sort().join('/')
}

// For two externally shifted intervals of lengths 3 and 2, Z has
// exactly 6 runs with gaps >=1. Break at each gap >=2 omitted powers.
function* plans(){
 const all=new Set()
 for(let size of [14,16]){
  function* generate(runs,left){
   if(runs.length<6){
    for(let k=1;k<=left-5+runs.length;k++)yield* generate([...runs,k],left-k)
    return
   }
   if(left)return
   for(let mask=0;mask<32;mask++){
    let b=1
    for(let i=0;i<5;i++)b+=(mask>>i)&1
    if(b<4||size!==12+2*(6-b-runs.filter(x=>x===1).length))continue
    let p=[],Z=[]
    for(let i=0;i<6;i++){
     let t=Z.length?Z.at(-1)+2:0
     for(let j=0;j<runs[i];j++)Z.push(t+j)
     if(i===5||mask>>i&1){
      function coeffs(k){
       const s=new Set()
       for(let x of Z)for(let h=x;h<x+k;h++)if(!s.delete(h))s.add(h)
       return [...s].sort((a,b)=>a-b)
      }
      p.push({w:Z.length,hi:Z.at(-1)+3,z:coeffs(2),v:coeffs(3)})
      Z=[]
     }
    }
    for(let name of ['z','v'])assert.equal(p.reduce((a,t)=>a+t[name].length,0),12)
    const id=key(p)
    if(!all.has(id)){all.add(id);yield p}
   }
  }
  yield* generate([],size)
 }
}
function prove(variants){
let total={plans:0,go:0,calls:0,matches:0,lifts:0}
for(const p of variants){
 const M=Math.max(...p.map(a=>a.hi))
 assert(M<=1024)
 for(let d=2;d<=2*M;d++)test(p,d,total)
 if(p.every(a=>a.z.length+a.v.length<p.length))test(p,2*M+1,total,true)
 total.plans++
}
return {...total,open:0,done:true}
}
if(require.main===module)console.log(JSON.stringify(prove(plans())))
const signature=p=>p.map(a=>[a.z.join('.'),a.v.join('.')].join(':')).sort().join('/')
module.exports={prove,plans,signature}

