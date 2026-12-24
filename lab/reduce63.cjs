'use strict'
// Replay built-in records only. Use separate add-ons, caches and stores.
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const os=require('node:os'),fs=require('node:fs'),path=require('node:path')
const roots=[path.resolve(process.argv[2]),path.join(__dirname,'..')]
const rounds=Number(process.argv[3]||3)
const sample=Number(process.argv[4]||8192)
const results=new Map()
function measure(root,round){
  const version=require(path.join(root,'package.json')).version
  const get=rel=>require(path.join(root,rel))
  // Clear the optional trial memo once per independent run.
  delete require.cache[require.resolve(path.join(root,'transfer/reduce.cjs'))]
  const {native}=get('engine/backend.cjs'),{archiveRow,reduce,Subsets}=get('transfer/reduce.cjs')
  const {Knowledge}=get('transfer/knowledge.cjs')
  const dir=fs.mkdtempSync(path.join(os.tmpdir(),'kap63-reduce-'))
  let bank,sub
  try{
    native.reset()
    assert.equal(get('transfer/archive.cjs').attach(native),383271)
    const a=Array.from({length:sample},(_,i)=>archiveRow(Math.floor(383271*i/sample)))
    bank=new Knowledge(dir,true)
    const rows=bank.db.prepare('select * from live_facts where kind=0 and id%19=0 order by id limit ?').all(sample)
    assert(rows.length>0)
    const lesson=bank.lesson()
    function bench(stage,values,fn,strict=true){
      const start=performance.now()
      const answers=values.map(fn),ms=performance.now()-start
      const ok=answers.filter(Boolean)
      const sha=createHash('sha256').update(JSON.stringify(answers)).digest('hex')
      if(stage==='revisit-4096')assert(answers.slice(-128).every(Boolean))
      const row={version,round,stage,count:values.length,ms,ok:ok.length,sha}
      if(strict&&results.has(stage))assert.equal(sha,results.get(stage))
      if(stage.startsWith('systems'))row.deleted=answers.reduce((s,x,i)=>s+(x?JSON.parse(values[i].key)[1].length-JSON.parse(x.key)[1].length:0),0)
      results.set(stage,sha)
      console.log(JSON.stringify(row))
    }
    const extra=Array.from({length:4095},(_,i)=>JSON.parse(archiveRow(i).key))
    for(const n of [1,4096]){
      if(n===1)bank.apply('test',[],[[0,0,1,0,1,0,1,1,0]],[],false)
      else bank.apply('test',[],extra,[],false)
      const actual=bank.db.prepare('select count(*) as n from live_facts where kind=1').get().n
      assert.equal(actual,n)
      sub?.db?.close()
      sub=new Subsets(bank.file,bank.pairBits||bank.bits,bank.ram.share(),bank.reads)
      native.hints(bank.pairBits||bank.bits)
      if(bank.pairShapes)assert.equal(native.refine(bank.pairShapes,7,new Int32Array(73)),1)
      // Build connected, independently verifiable strict extensions.
      const supersets=[]
      const {digest,rule}=get('transfer/verify.cjs')
      for(const record of extra){
        if(supersets.length===128)break
        const seen=new Set()
        let c=-1,p=-1
        for(let i=1;i<record.length;i+=4)for(let j of [0,1]){
          c=Math.max(c,record[i+j]);p=Math.max(p,record[i+2+j])
          seen.add(record[i+j]*37+record[i+2+j])
        }
        next:for(let u=0;u<=c;u++)for(let v=0;v<=p;v++){
          if(seen.has(u*37+v))continue
          const r=record.concat(u,c+1,v,v?0:1)
          if(!rule(r))continue
          const key=JSON.stringify(r),origin='test',reason='pair'
          assert(get('transfer/reduce.cjs').covers(JSON.stringify(record),key,1))
          supersets.push({key,origin,kind:1,reason,digest:digest(key,reason,origin)})
          break next
        }
      }
      assert.equal(supersets.length,128)
      const data=n===1?a:a.concat(supersets)
      bench('revisit-'+n,data,r=>sub.search(r))
    }
    bench('minimize',a,r=>reduce(r))
    bench('systems',rows,r=>reduce(r),false)
    bench('systems-warm',rows,r=>reduce(r),false)
    if(lesson){
      native.teach(lesson.words)
      bench('refresh',Array(15).fill(lesson.words),keys=>native.teach(keys))
    }
  }finally{
    sub?.db?.close()
    bank?.close()
    for(const f of fs.readdirSync(dir))fs.unlinkSync(path.join(dir,f))
    fs.rmdirSync(dir)
  }
}
for(let round=0;round<rounds;round++)for(const j of [round%2,1-round%2])measure(roots[j],round)

