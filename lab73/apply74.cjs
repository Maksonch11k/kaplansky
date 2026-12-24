'use strict'
// A/B on identical restored cursors and identical exclusive ends. Does
// not open the production DB. Both sides use the same local warm rules.
const {native}=require('../engine/backend.cjs')
const dense=require('../engine/dense67.cjs')
const {DatabaseSync}=require('node:sqlite')
const {resolve}=require('node:path')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const fs=require('node:fs')
const folder=resolve(__dirname,'../state')
const db=new DatabaseSync('file:'+resolve(folder,'bench-734.sqlite')+'?immutable=1',{readOnly:true})
const {rec,digest}=db.prepare('select rec,digest from runs').all().find(r=>{const x=JSON.parse(r.rec);return x.n===10&&x.m===10&&x.import72})
assert.equal(createHash('sha256').update(rec).digest('hex'),digest)
const r=JSON.parse(rec)
db.close()
const raw=fs.readFileSync(resolve(folder,'pairs-734.bin'))
const limit=Number(process.argv[2]||512)
const id=native.index74(0,0,Int32Array.of(10,10)),status=new Int32Array(2)
const t0=performance.now()
const bank=require('../transfer/archive.cjs').attach(native)
const packed=new Int32Array(74*2048)
let n=0,total=0
const recent=[]
function flush(){
 if(!n)return
 assert(native.index74(5,id,packed.subarray(0,n))>=0)
 n=0
}
for(let p=0;p<raw.length;){
 const len=raw[p++],a=raw.subarray(p,p+len);p+=len
 if(a[0]&&a[0]!==10)continue
 if(n+len+1>packed.length)flush()
 packed[n++]=len;packed.set(a,n);n+=len;total++
 recent[total%2048]=a
}
flush()
const stored=native.index74(6,id,Int32Array.of(0,bank))
assert(stored>0&&native.index74(2,id,status)===1)
assert.equal(native.refine(Int32Array.of(1),6,new Int32Array()),1)
for(const buf of recent)native.rule(Int32Array.from(buf),1)
console.log(JSON.stringify({total,stored,bank,ms:Math.round(performance.now()-t0)}))
const all=[]
function run(x,indexed74,until){
 const before=performance.now()
 const {cursor}=x.parts[0]
 let observed=0
 const y=dense.slice(x.edges,cursor,limit+(until?1:0),{deferred:true,learning:true,fullLearning:true,indexed74,blocks73:1,until,onConflict:p=>true,onUse:p=>{observed++}})
 const ms=Math.round(performance.now()-before)
 assert.equal(y.open,0)
 if(until)assert(y.done)
 const s=y.stats
 assert.equal(s.byRule,observed)
 return {cursor:y.cursor,rec:{ms,tests:y.tests,pruned:s.byRule,fast:s.last74,checks:s.checks74,byDiff:s.byDifference,core:s.byBlocks73}}
}
const tasks=r.tasks.slice().sort((x,y)=>x.index-y.index).slice(0,r.workers)
for(const x of tasks){
 const a=run(x,false)
 const b=run(x,true,a.cursor)
 assert(b.rec.tests<=a.rec.tests)
 const out={id:x.index+1,a:a.rec,b:b.rec}
 all.push(out)
 console.log(JSON.stringify(out))
}
console.log('totals',JSON.stringify(['a','b'].map(k=>all.reduce((a,x)=>{
 for(const [name,v] of Object.entries(x[k]))a[name]=(a[name]||0)+(v||0)
 return a
},{}))))
