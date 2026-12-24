'use strict'
const assert = require('node:assert/strict')
const root = require('node:fs').existsSync(__dirname+'/double.cjs') ? './' : '../../dense_6x10/general_turbo63_release/proofs/group/'
const {double} = require(root+'double.cjs')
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
const block = x => Math.floor(x/32)
const local = x => x%32
function test(p,d,stats,simple=false){
 const n=p.length
 const A=[], B=[]
 const minR=1+Math.max(...p.flatMap(x=>[x.z,x.v].map(S=>new Set(S.map(y=>y%d)).size)))
 if(minR>n)return
 const coset=Array(n)
 function add(i,j,h){
   coset[i]=j
   for(let [m,S] of [[A[j],p[i].z],[B[j],p[i].v]])for(let x of S){
     assert(x>=0&&x<32)
     const k=(x+h)%d
     if(!m.has(k))m.set(k,[])
     m.get(k).push(x+32*i)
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
   assert(p.every(a=>a.z.length+a.v.length===4))
   for(let i=0;i<n;i++){A.push(new Map());B.push(new Map());add(i,i,0)}
   match(-1,1)
 }else place(0)
}

function key(p){
 return p.map(a=>[a.w,a.hi,a.z.join('.'),a.v.join('.')].join(':')).sort().join('/')
}
// Enumerate ordered compositions and all binary gap choices independently.
function audit(plans){
 const all=new Set()
 function slots(Z,w){
   const S=new Set()
   for(let x of Z)for(let j=0;j<w;j++)if(!S.delete(x+j))S.add(x+j)
   return Array.from(S).sort((a,b)=>a-b)
 }
 function pick(p,left,diff){
   if(!left){
     if(p.length>=4&&!diff)all.add(key(p))
     return
   }
   if(p.length>=6||p.length+left<4)return
   for(let w=1;w<=left-Math.max(0,3-p.length);w++)for(let bits=0;bits<2**(w-1);bits++){
     const Z=[0]
     for(let i=0;i<w-1;i++)Z.push(Z.at(-1)+1+((bits>>i)&1))
     const z=slots(Z,2),v=slots(Z,3)
     pick([...p,{z,v,w,hi:Z.at(-1)+3}],left-w,diff+z.length-v.length)
   }
 }
 pick([],12,0)
 assert.deepEqual(plans.map(key).sort(),[...all].sort())
}

const plans=[...double(12)]
audit(plans)
let total={go:0,calls:0,matches:0,lifts:0}
for(let [i,p] of plans.entries()){
 const M=Math.max(...p.map(a=>a.hi)),simple=p.every(a=>a.z.length+a.v.length<p.length)
 const stats={go:0,calls:0,matches:0,lifts:0}
 for(let d=2;d<=2*M;d++)test(p,d,stats)
 if(simple)test(p,2*M+1,stats,true)
 for(let k in total)total[k]+=stats[k]
 console.log(JSON.stringify({id:i+1,key:key(p),M,simple,...stats,open:0}))
}
console.log(JSON.stringify({plans:plans.length,...total,open:0,done:true}))
