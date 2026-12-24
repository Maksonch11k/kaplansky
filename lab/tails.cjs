'use strict'
// Compare exact ordinal intervals. To include published releases, set
// KAP_50 and/or KAP_44 to their installation folders.
const path=require('node:path'),assert=require('node:assert/strict')
const {createHash}=require('node:crypto')
const home=path.resolve(__dirname,'..')
function engine(at,extra={}){
  const root=path.resolve(at)
  const {native}=require(path.join(root,'engine/backend.cjs'))
  const {slice}=require(path.join(root,'engine/turbo.cjs'))
  assert.equal(typeof native?.walk,'function')
  return {native,slice,extra,version:require(path.join(root,'package.json')).version}
}
const old=process.env.KAP_44&&engine(process.env.KAP_44)
const base=process.env.KAP_50?engine(process.env.KAP_50):engine(home,{tail:false})
const current=engine(home)
const sets=process.argv.slice(2)
for(const name of (sets.length?sets:['tails'])){
  const tasks=require('./'+name+'.json')
  const variants=((name==='tails'||name==='active')&&old)?[old,base,current]:[base,current]
  for(let round=0;round<3;round++){
    for(const v of (round===1?variants.slice().reverse():variants)){
      v.native.reset()
      for(const [index,t] of tasks.entries()){
        const {n,m,E}=t
        function cursor(path){
          return path?.length?{v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')}:null
        }
        let pos=t.from||cursor(t.start),until=t.until||cursor(t.end)
        let nodes=0,probes=0,cuts=0,calls=0
        const start=performance.now()
        do{
          const z=v.slice(n,m,E,pos,65536,{local:true,until,...v.extra})
          assert(z.open===0&&!z.samples.length&&z.done===!z.cursor)
          nodes+=z.tests;cuts+=z.stats.byTail||0;probes+=z.stats.tailProbes||0
          pos=z.cursor
          assert(++calls<32)
        }while(pos)
        const ms=performance.now()-start
        console.log(JSON.stringify({name,version:v.extra.tail===false?'off':v.version,
          n,m,index,i:t.i,round,ms,nodes,cuts,probes}))
      }
    }
  }
}

