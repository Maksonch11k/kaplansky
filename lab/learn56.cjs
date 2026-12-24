'use strict'
// Real published 5.5 or an on/off comparison in the same binary.
// All intervals use the same ordinal stops, not a fixed work budget.
const assert=require('node:assert/strict')
const path=require('node:path')
const {createHash}=require('node:crypto')
const here=path.join(__dirname,'..')
function engine(folder,learning){
  const root=path.resolve(folder)
  const {native}=require(path.join(root,'engine/backend.cjs'))
  const {slice}=require(path.join(root,'engine/turbo.cjs'))
  const version=require(path.join(root,'package.json')).version
  assert(native?.walk)
  return {native,version,learning,slice}
}
const old=engine(process.env.KAP_55||here,false),next=engine(here,true)
const sets=process.argv.slice(2)
for(const name of (sets.length?sets:['live55','live52','three','long'])){
 const tasks=name==='three'?require('./live53.json').filter(t=>t.n===3):require('./'+name+'.json')
 for(let round=0;round< +(process.env.KAP_ROUNDS||3);round++){
  for(const v of (round%2?[next,old]:[old,next])){
   v.native.reset()
   if(v.learning)require('../transfer/archive.cjs').attach(v.native)
   for(const [index,t] of tasks.entries()){
    const {n,m,E}=t
    const mark=path=>path?.length?{v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')}:null
    let pos=t.from||mark(t.start),until=t.until||mark(t.end),calls=0
    const stat={nodes:0}
    const start=performance.now()
    do{
      const z=v.slice(n,m,E,pos,65536,{local:true,until,learning:v.learning})
      assert(!z.open&&!z.samples.length&&z.done===!z.cursor)
      stat.nodes+=z.tests
      for(const field of ['ruleChecks','byRule','learnedRules','removedPairs','ruleProofs','ruleJumps','portableRules','ruleEquations','ruleOverlaps','ruleSubsets','ruleArchive','directTrials','byTail']){
        stat[field]=(stat[field]||0)+(z.stats[field]||0)
      }
      pos=z.cursor
      assert(++calls<128)
    }while(pos)
    const ms=performance.now()-start
    console.log(JSON.stringify({version:v.version,learning:v.learning,name,n,m,index,round,ms,...stat}))
   }
  }
 }
}
