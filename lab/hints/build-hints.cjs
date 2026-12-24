'use strict'
// Invoke in the root of a clean native build with the ordinary budgets.
process.env.KAP_REDUCE_HINTS='0'
process.env.KAP_REQUIRE_NATIVE='1'
delete process.env.KAP_REDUCE_DEEP
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path')
const dir=path.resolve('transfer'),get=x=>require(path.join(dir,x))
const {sha,digest}=get('verify.cjs')
const {reduce,valid,covers}=get('reduce.cjs')
const {sha:archive,total}=get('knowledge.json')
async function main(){
 const t=performance.now(),u=process.threadCpuUsage()
 const raw=fs.readFileSync(path.join(dir,'knowledge.gz'))
 assert.equal(sha(raw),archive)
 const data=Buffer.alloc(total*34+32)
 data.write(archive,0,32,'hex')
 const input=require('node:stream').Readable.from([raw]).pipe(require('node:zlib').createGunzip())
 const lines=require('node:readline').createInterface({input})
 let id=0,compact=0,deleted=0,skips=0
 for await(const line of lines){
   const [key,reason,origin]=JSON.parse(line)
   const pos=32+34*id++
   const r={id,key,reason,origin,digest:digest(key,reason,origin),kind:0}
   const [rank,R]=JSON.parse(key)
   if(R.length>15){skips++;continue}
   const x=reduce(r)
   if(!x){skips++;continue}
   if(x.key!==key){
     assert(covers(x.key,key,0))
     assert(valid({...x,origin,kind:0,digest:digest(x.key,x.reason,origin)}))
     compact++
   }
   const [n,S]=JSON.parse(x.key)
   assert.equal(rank,n)
   let j=0,mask=0
   for(let p=0;p<R.length&&j<S.length;++p)if(JSON.stringify(R[p])===JSON.stringify(S[j])){mask|=1<<p;j++}
   assert(j&&j===S.length)
   deleted+=R.length-j
   data.write(r.digest,pos,32,'hex')
   data.writeUInt16LE(mask|(x.reason==='failed'?32768:0),pos+32)
   if(id%50000===0)console.error(id,performance.now()-t)
 }
 assert.equal(id,total)
 const v=process.threadCpuUsage(u)
 fs.writeFileSync(path.join(dir,'deletions64.bin'),data,{flag:'wx'})
 console.log(JSON.stringify({archive,sha:sha(data),id,compact,deleted,skips,bytes:data.length,ms:performance.now()-t,cpu:(v.user+v.system)/1000,rss:process.resourceUsage().maxRSS}))
}
main().catch(e=>{console.error(e);process.exitCode=1})
