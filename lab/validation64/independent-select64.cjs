'use strict'
const path=require('node:path'), assert=require('node:assert/strict')
const sha=x=>require('node:crypto').createHash('sha256').update(JSON.stringify(x)).digest('hex')
const ref=path.resolve(process.argv[2])
const {inventory,enumerateRange,slice}=require(path.join(ref,'engine/turbo.cjs'))
const {native}=require(path.join(ref,'engine/backend.cjs'))
const {attach}=require(path.join(ref,'transfer/archive.cjs'))
const sizes=[[8,8],[8,10],[10,10],[10,12],[12,12],[12,14]]
const reserve=process.argv[3]==='reserve'
const intervals=reserve||process.argv[3]==='intervals'
const budget=reserve?4096:8192,limit=intervals?3:5,rows=[]
for(const [n,m] of sizes){
  const count=Number(inventory(n,m).chosen)
  assert(Number.isSafeInteger(count))
  let taken=0
  native.reset();assert.equal(attach(native),383271)
  for(let j=0;j<320&&taken<limit;j++){
    const i=Math.floor((reserve?j*Math.sqrt(5)+0.876953125:j*Math.SQRT2+0.3701171875)%1*count)
    enumerateRange(n,m,i,1,E=>{
      const z=slice(n,m,E,null,budget,{local:true})
      assert(!z.open&&!z.samples.length)
      if(!z.cursor)return
      if(intervals){
        rows.push({n,m,i,E,from:null,until:z.cursor,tests:z.tests})
        taken++
        console.error(n,m,j,i,z.stats.maxDepth,z.tests)
        return
      }
      const mark=p=>({v:4,path:p,hash:sha(['turbo4',n,m,E,true,p])})
      let best
      for(let d=0;d<z.cursor.path.length;d++){
        if(!z.cursor.path[d])continue
        const hi=z.cursor.path.slice(0,d+1),lo=hi.slice()
        --lo[d]
        const from=mark(lo),until=mark(hi)
        const r=slice(n,m,E,from,budget+1,{local:true,until})
        assert(!r.open&&!r.samples.length)
        if(r.done&&r.tests>=(best?.tests||1))best={n,m,i,E,from,until,tests:r.tests}
      }
      console.error(n,m,j,i,z.stats.maxDepth,best?.tests)
      if(best?.tests>=256){rows.push(best);taken++}
    })
  }
  assert.equal(taken,limit,n+'x'+m+': '+taken)
}
console.log(JSON.stringify(rows))
