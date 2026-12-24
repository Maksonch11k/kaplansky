'use strict'
// Replay the same labelled problem as research/bench_10x10/compare.cpp.
// The worker never uses the five-column stopping condition.
const {fixture}=require('../engine/dense67.cjs')
const {rows}=require('./inputs.cjs')
const assert=require('node:assert/strict')
const mask=(1n<<64n)-1n
function fingerprint(E){
  let h=14695981039346656037n
  for(const a of E.map(([i,j,p,q])=>1000*i+100*j+10*p+q).sort((a,b)=>a-b))
    h=((h^BigInt(a))*1099511628211n)&mask
  return h
}
function run(r,budget=50000){
  let digest=0n
  const t0=performance.now()
  const x=fixture(r.code,r.seed,null,budget,{onOpen(E){digest=(digest+fingerprint(E))&mask}})
  return {code:r.code,status:x.done?x.open?'live':'closed':'limit',tests:x.tests,live:x.open,
          recheckSteps:x.stats.recheckSteps,digest:String(digest),us:Math.round((performance.now()-t0)*1000)}
}
function audit(){
  const fs=require('node:fs'),path=require('node:path')
  const [hdr,...data]=fs.readFileSync(path.join(__dirname,'../../../bench_10x10/results/paired.csv'),'utf8').trim().split(/\r?\n/)
  const cols=hdr.split(',')
  const refs=new Map()
  for(const line of data){
    const fields=line.split(',')
    const r=Object.fromEntries(cols.map((n,i)=>[n,fields[i]]))
    if(r.order==='dense'&&r.rep==='0')refs.set(r.code,r)
  }
  const timed=[]
  for(const r of rows){
    const x=run(r),y=refs.get(x.code)
    for(const k of ['status','tests','live','recheckSteps','digest'])assert.equal(String(x[k]),y[k],x.code+' '+k+' '+x[k]+' '+y[k])
    timed.push(x)
  }
  console.log(JSON.stringify(timed))
}
if(require.main===module)audit()
module.exports={run}
