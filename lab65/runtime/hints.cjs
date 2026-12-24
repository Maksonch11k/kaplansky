'use strict'
// Input is data. No eval, source plugins, trusted scores or access to existing databases.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
module.exports=function inject(root,store,name){
 if(!name)return
 const start=performance.now()
 assert(/^[a-zA-Z0-9_-]+\.json$/.test(name))
 const file=path.join(__dirname,'inputs',name)
 const stat=fs.lstatSync(file)
 assert(stat.isFile()&&stat.size<=8*1024*1024)
 const raw=fs.readFileSync(file)
 const {sha,digest}=require(root+'/transfer/verify.cjs')
 const {verified}=require(root+'/transfer/knowledge.cjs')
 const {version}=require(root+'/store.cjs')
 const {format,build,items}=JSON.parse(raw)
 assert.equal(format,'kap-claims/1')
 assert.equal(build,version)
 assert(Array.isArray(items)&&items.length<=4096)
 const systems=[],pairs=[],seen=new Set(),origin='exp-'+sha(raw).slice(0,32)
 for(const row of items){
  assert(Array.isArray(row)&&row.length===2)
  const [reason,data]=row,kind=+(reason==='pair'),key=JSON.stringify(data)
  assert(!seen.has(key));seen.add(key)
  assert(verified({kind,key,reason,origin,digest:digest(key,reason,origin)}),'Unproved experimental claim')
  if(kind)pairs.push(data)
  else systems.push([key,reason,origin])
 }
 // All claims rechecked before the transaction. Reuse 6.4 admission and RAM publication.
 const {fresh}=store.bank.apply(origin,systems,pairs,[],false)
 for(const row of fresh)store.accept(...row)
 return {digest:sha(raw),requested:items.length,added:fresh.length,wall:performance.now()-start}
}
