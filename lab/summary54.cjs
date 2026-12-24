'use strict'
const fs=require('node:fs'),path=require('node:path')
const assert=require('node:assert/strict')
const median=a=>a.slice().sort((x,y)=>x-y)[Math.floor(a.length/2)]
for(const f of process.argv.length>2?process.argv.slice(2):['parallel54','workers54','recent_parallel54','recent_workers54','three54']){
  const rows=fs.readFileSync(path.join(__dirname,f+'.jsonl'),'utf8').trim().split(/\r?\n/).map(x=>JSON.parse(x))
  const together=rows[0].workers
  assert(rows.every(x=>x.workers===together&&x.n===rows[0].n&&x.m===rows[0].m&&x.ms>0&&x.nodes>0))
  const rounds=Array.from(new Set(rows.map(r=>r.round))).sort((a,b)=>a-b)
  const indices=together?[]:(f.startsWith('recent')?require('./recent54.json'):require('./live54.json')).map(t=>t.i)
  const data={}
  for(const version of ['5.2.0','5.3.0','5.4.0']){
    const v=rows.filter(r=>r.version===version)
    const groups=[...new Set(v.map(x=>x.round))].map(id=>v.filter(x=>x.round===id))
    assert(groups.length>0&&groups.length%2===1)
    assert.deepEqual(groups.map(g=>g[0].round).sort((a,b)=>a-b),rounds)
    for(const g of groups){
      if(together) assert.equal(g.length,1)
      else assert.deepEqual(g.map(r=>r.i),indices)
    }
    const metric=k=>median(groups.map(g=>g.reduce((s,x)=>s+x[k],0)))
    const result=data[version]={all:metric('ms'),nodes:metric('nodes')}
    for(const i of indices)result[i]=median(v.filter(x=>x.i===i).map(x=>x.ms))
  }
  console.log(f,'times in milliseconds and speedups')
  for(const key of ['all',...indices,'nodes']){
    const [a,b,c]=Object.values(data).map(v=>v[key])
    console.log(key,Math.round(a),Math.round(b),Math.round(c),(a/c).toFixed(3),(b/c).toFixed(3))
  }
}
