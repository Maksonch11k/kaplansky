'use strict'
const fs=require('node:fs'),path=require('node:path')
const assert=require('node:assert/strict')
function median(values){
  const a=values.slice().sort((x,y)=>x-y)
  const m=a.length>>1
  return a.length%2?a[m]:(a[m]+a[m-1])/2
}
const files=process.argv.slice(2)
for(const name of files.length?files:['comparison53','control53','repeat53','workers53','parallel53']){
  const file=path.join(__dirname,name+'.jsonl')
  if(!fs.existsSync(file))continue
  const lines=fs.readFileSync(file,'utf8').trim().split(/\r?\n/).map(x=>JSON.parse(x))
  for(const n of new Set(lines.map(x=>x.n))){
    const rows=lines.filter(x=>x.n===n)
    const keys=new Set(rows.map(x=>[x.i,x.key].join('/')))
    const rounds=new Set(rows.map(x=>x.round))
    const [old,now]=['5.2.0','5.3.0'].map(version=>{
      const list=rows.filter(x=>x.version===version)
      const batches=[...rounds].map(r=>list.filter(x=>x.round===r))
      for(const b of batches){
        assert.equal(b.length,keys.size)
        assert.deepEqual(new Set(b.map(x=>[x.i,x.key].join('/'))),keys)
      }
      const totals=k=>batches.map(b=>b.reduce((v,x)=>v+(x[k]||0),0))
      const times=totals('ms')
      return {ms:median(times),nodes:median(totals('nodes')),packing:median(totals('packing')),
        rounds:times.map(Math.round),byKey:[...keys].map(k=>median(list.filter(x=>[x.i,x.key].join('/')===k).map(x=>x.ms)))}
    })
    const ratio=old.ms/now.ms
    const each=old.byKey.map((time,i)=>+(time/now.byKey[i]).toFixed(2))
    delete old.byKey;delete now.byKey
    if(!('packing' in rows[0])){delete old.packing;delete now.packing}
    console.log(JSON.stringify({name,n,m:rows[0].m,old,now,ratio:+ratio.toFixed(3),
      each:rows[0].workers?undefined:Object.fromEntries([...keys].map((k,i)=>[k,each[i]]))}))
  }
}
