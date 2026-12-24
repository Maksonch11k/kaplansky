'use strict'
// A proof run stops on the first inconclusive or budget-limited result.
const {solve}=require('./run.cjs')
const args=process.argv.slice(2)
const cases=[]
for(const L of [4,32,3])for(let m=8;m<=(L===3?15:10);m++)cases.push([L,m])
if(args.some(k=>!cases.some(a=>a.join('/')===k)))throw Error('Use L/m, for example 3/15, 4/10, 32/10')
for(const [L,m] of cases){
  if(args.length&&!args.includes(L+'/'+m))continue
  const x=solve(L,m,10000000)
  console.log(JSON.stringify(x))
  if(!x.done||x.open!==0)throw Error('Inconclusive')
}
