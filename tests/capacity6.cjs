'use strict'
process.env.KAP_KNOWLEDGE_RAM??='off'
// Synthetic load only. All patterns contain the same provable rectangle.
// This measures storage and replay, not two million independent discoveries.
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {Knowledge,Reader}=require('../transfer/knowledge.cjs')
const {native}=require('../engine/backend.cjs')
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'kap6-scale-'))
const size=Number(process.argv[2]||2000000)
assert(size>=3000&&size<=2000000)
function sample(i){
  const a=[0,0,1,0,1,0,1,1,0]
  for(let j=2;j<=11;j++){
    a.push(0,j,j,i%j)
    i=Math.floor(i/j)
  }
  return a
}
let bank,reader
try{
  const start=performance.now()
  bank=new Knowledge(dir)
  for(let i=0;i<size;i+=2000){
    const rules=[]
    for(let j=i;j<Math.min(i+2000,size);j++)rules.push(sample(j))
    const result=bank.apply('load',[],rules,[],false)
    assert.equal(result.out.pairs,rules.length)
  }
  const key=JSON.stringify(sample(0))
  bank.apply('test',[],[],[[key,11,45,true]],false)
  const finish=performance.now()
  assert.equal(bank.info().pairs,size)
  bank.close()
  const bytes=fs.statSync(path.join(dir,'knowledge.sqlite')).size
  bank=new Knowledge(dir)
  assert.equal(bank.info().pairs,size)
  assert.equal(bank.leaders()[0].key,key)
  assert.equal(bank.leaders()[0].hits,11)
  let warm=0,old=false
  bank.warm(k=>{++warm;old||=k===key})
  assert(warm<2048&&old)
  reader=new Reader(bank.share())
  const ram=bank.info().ram
  if(process.env.KAP_KNOWLEDGE_RAM==='full'){
    assert(ram.full)
    assert.equal(ram.records,size)
  }
  const tag=native.rule(Int32Array.from(sample(2222)),2)
  assert(reader.load(tag,20)>0)
  console.log({size,bytes,warm,ram,firstStillHot:old,ingestSeconds:(finish-start)/1000,reopenSeconds:(performance.now()-finish)/1000,rss:process.memoryUsage().rss})
}finally{
  reader?.close();bank?.close()
  for(const name of fs.readdirSync(dir))fs.unlinkSync(path.join(dir,name))
  fs.rmdirSync(dir)
}
