'use strict'
// node lab/speed53.cjs PATH_TO_TURBO52 [rounds] [live53 or live52] PATH_TO_TURBO53
const path=require('node:path'), assert=require('node:assert/strict')
const {createHash}=require('node:crypto')
function engine(folder,version){
  const root=path.resolve(folder)
  const {native}=require(path.join(root,'engine/backend.cjs'))
  const {slice}=require(path.join(root,'engine/turbo.cjs'))
  assert.equal(typeof native?.walk,'function')
  assert.equal(require(path.join(root,'package.json')).version,version)
  return {native,slice,version}
}
const old=engine(process.argv[2],'5.2.0'), fresh=engine(process.argv[5]||path.join(__dirname,'..'),'5.3.0')
const rounds=Number(process.argv[3]||3), set=process.argv[4]||'live53'
assert(Number.isInteger(rounds)&&rounds>0)
const tasks=require('./'+set+'.json')
for(let round=0;round<rounds;round++){
  for(const v of [old,fresh])v.native.reset()
  for(const [index,t] of tasks.entries()){
    const {n,m,E}=t
    function cursor(path){
      assert(path?.length)
      return {v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')}
    }
    const start=cursor(t.start),until=cursor(t.end)
    for(const v of ((index+round)%2?[fresh,old]:[old,fresh])){
      let pos=start,nodes=0,tail=0,packing=0,probes=0,calls=0
      const begin=performance.now()
      do{
        const z=v.slice(n,m,E,pos,65536,{local:true,until})
        assert(z.open===0&&!z.samples.length&&z.done===!z.cursor)
        nodes+=z.tests
        tail+=z.stats.byTail||0
        packing+=z.stats.byPacking||0
        probes+=(z.stats.packingProbes||0)+(z.stats.tailProbes||0)
        pos=z.cursor
        assert(++calls<128)
      }while(pos)
      const ms=performance.now()-begin
      console.log(JSON.stringify({set,version:v.version,n,m,index,i:t.i,key:t.key,round,ms,nodes,tail,packing,probes}))
    }
  }
}
