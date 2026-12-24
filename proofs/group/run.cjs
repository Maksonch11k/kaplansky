'use strict'
const {plans}=require('./blocks.cjs')
const {ok}=require('./merge.cjs')
const {certificate:js}=require('../../engine/group.cjs')
const {native}=require('../../engine/backend.cjs')
const data=new Int32Array(4096)
function certificate(g,R){
 if(!native)return js(g,R)
 data[0]=g;data[1]=R.length
 let n=2
 for(let r of R){data[n++]=r.length;for(let x of r)data[n++]=x}
 if(n>data.length)return js(g,R)
 const a=native.certificate(data)
 if(a===-1)return js(g,R)
 if(a!==2&&a!==4&&a!==0)throw Error('unknown')
 return a
}

function emit(w,v){if(w.at(-1)===-v)w.pop();else w.push(v)}
function times(w,a){for(let j=0;j<Math.abs(a);j++)emit(w,Math.sign(a))}
function translate(w,u,v,s=2){
 const t=[]
 times(t,-v);emit(t,s);times(t,u)
 for(let a of w)emit(t,a)
 return t
}
function relation(a,b){
 let c=a.slice()
 for(let j=b.length-1;j>=0;j--)emit(c,-b[j])
 while(c.length&&c[0]===-c.at(-1))c=c.slice(1,-1)
 outer:for(let j=1;2*j<=c.length;j++)if(c.length%j===0){
   for(let i=j;i<c.length;i++)if(c[i]!==c[i%j])continue outer
   c=c.slice(0,j);break
 }
 let k=0
 for(let j=1;j<c.length;j++)if(Math.abs(c[j])>Math.abs(c[k]))k=j
 c=c.slice(k).concat(c.slice(0,k))
 return c
}

function solve(L,m,limit=1e7){
 if(!((L===3&&m>=8&&m<=15)||((L===4||L===32)&&m>=8&&m<=10)))throw Error('Supported L=3 at 8..15, L=4 or 32 at 8..10')

 return runPlans(L,m,limit,L===32?require('./double.cjs').double(m):plans(L,m),ok)
}
function runPlans(L,m,limit,forms,filter){
 const memo=new Map()
 const start=performance.now(),stats={L,m,plans:0,port:0,tests:0,open:0,group:0,new:0,done:true}
 for(let p of forms){
   stats.plans++


   if(!filter(p)){stats.port++;continue}
   if(process.env.VERBOSE)console.error(stats.plans,p.length,stats.tests,Math.round(performance.now()-start))
   const r=p.length,Y=Array(r),R=[],out=[],into=[],E=[]
   Y[0]=[]
   for(let i=0;i<r;i++){
     for(let u of p[i].z)out.push([i,u,0])
     for(let v of p[i].v)into.push([i,v,0])
   }
   function fit(i,u,j,v){
     if(i===j)return false
     let t=j
     for(let k=0;k<E.length;k++){
       let change=false
       for(let [a,b,c,d] of E)if(a===t&&b===u&&d===v){t=c;change=true;break}
       if(t===i)return false
       if(!change)break
     }
     for(let [a,b,c,d] of E){
       if(a===i&&c===j){
         if(Math.abs(b-u)!==Math.abs(d-v)||Math.abs(b-u)===1)return false
       }
       if(a===j&&c===i&&b-v+d-u===0)return false
     }
     return true
   }
   function go(){
     stats.tests++
     if(stats.tests>=limit){stats.done=false;return}
     if(E.length===out.length){stats.open++;if(!stats.sample)stats.sample={p,E:E.slice(),R:R.slice()};return}
     let choice=null,slot=null,side
     for(let s=0;s<2;s++){
       let X=s?into:out,Z=s?out:into
       for(let e of X){
         if(e[2]||!Y[e[0]])continue
         let [i,u]=e,prev=null,can=[]
         for(let f of Z){
            if(f[2])continue
            let [j,v]=f
            if(!Y[j]&&prev!==null&&p[j]===p[prev]&&j!==prev)continue
            if(!(s?fit(j,v,i,u):fit(i,u,j,v)))continue
            can.push(f)
            if(!Y[j])prev=j
         }
         if(!can.length)return
         if(!choice||can.length<choice.length){choice=can;slot=e;side=s}
       }
     }
     if(!slot)return
     slot[2]=1
     let [i,u]=slot
     for(let e of choice){
        let [j,v]=e
        let w=translate(Y[i],u,v,side?-2:2)
        let old=Y[j],add=false
        if(old){
          const c=relation(w,old)
          if(c.length){
             if(c.length===1)continue
             R.push(c)
             stats.group++
             let key=R.join(';'),ans=memo.get(key)
             if(ans===undefined){
               stats.new++;ans=!!certificate(2,R)
               if(memo.size<300000)memo.set(key,ans)
             }
             if(ans){R.pop();continue}
             add=true
          }
        }else Y[j]=w
        E.push(side?[j,v,i,u]:[i,u,j,v]);e[2]=1
        go()
        e[2]=0;E.pop()
        if(add)R.pop()
        Y[j]=old
        if(!stats.done)break
     }
     slot[2]=0
   }
   go()
   if(!stats.done)break
 }
 stats.ms=Math.round(performance.now()-start)
 return stats
}
module.exports={solve,runPlans}
if(require.main===module)console.log(JSON.stringify(solve(...process.argv.slice(2).map(Number))))









