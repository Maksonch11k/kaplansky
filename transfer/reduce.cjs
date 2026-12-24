'use strict'
// No solver state, guesses or popularity scores can certify an implication.
const {parentPort,workerData}=require('node:worker_threads')
const {native}=require('../engine/backend.cjs')
const {canonical}=require('./index.cjs')
const {hashWord,View}=require('./ram.cjs')
const {system,prove,rule,digest}=require('./verify.cjs')
const {DatabaseSync}=require('node:sqlite')
const pairBuffer=new Int32Array(73)
function minimizePairs(a){
  if(!Array.isArray(a)||a.length<9||a.length>73||!a.every(x=>Number.isSafeInteger(x)&&x>=0&&x<=512))return
  const size=native.refine(Int32Array.from(a),1,pairBuffer)
  if(size>=9)return Array.from(pairBuffer.subarray(0,size))
}
// Exact per-reducer memo for deletion trials only. Key equality includes
// the rank, the order and every letter. A miss or a cached failure never
// closes a branch. Admission in the coordinator uses an independent proof.
const deepDeletion=process.env.KAP_REDUCE_DEEP==='1'
// Keep two generations so one new key cannot flush all useful work.
// Bound the combined raw key length by the former 16384 * 512 limit.
// Every lookup compares the full key, including rank and letter order.
let trials=new Map(),previous=new Map(),characters=0
function remember(key,answer){
  if(trials.size>=32768||characters+key.length>4194304){
    previous=trials;trials=new Map();characters=0
  }
  characters+=key.length
  trials.set(key,answer)
  return answer
}
function trial(rank,words){
  const key=JSON.stringify([rank,words])
  if(key.length>512)return prove(rank,words)
  const old=trials.get(key)
  if(old!==undefined)return old
  const prior=previous.get(key)
  if(prior!==undefined){
    previous.delete(key)
    return remember(key,prior)
  }
  // For a single rank-two relator, try the 96-coset checker with
  // Nielsen simplification before spending thousands of table rows.
  // This is a reduced budget only for optional deletions. A miss keeps
  // the premise. Original and admitted proofs always use full verification.
  let answer
  if(!deepDeletion&&native?.certificate&&rank===2&&words.length===1){
    const w=words[0]
    const code=native.certificate(Int32Array.from([2,1,w.length,...w]))
    answer=code===2?'solvable':code===4?'failed':null
  }else answer=prove(rank,words)??null
  return remember(key,answer)
}
// Only for the original, exactly ordered historical rows. This memo
// proposes a subsequence and never authorizes a deletion or a proof.
const archiveHash='ae2c8db88aba551a1885cd52d3c17a2c21e653db78bc4e6e8e971581fe2492ca'
const hintsHash='e48b0fa3cdd8a28d750358d935a1daf92e6ec27f374618a63ed1b1e97baff137'
const hintRows=260222
let hints
function deletionHints(){
  if(hints!==undefined)return hints
  hints=null
  if(deepDeletion||process.env.KAP_REDUCE_HINTS==='0'||!native?.reprove)return null
  try{
    const meta=require('./knowledge.json')
    if(meta.sha!==archiveHash||meta.total!==hintRows)return null
    if(workerData?.role==='reduce'){
      // The coordinator validates before sharing. Verify this view once,
      // without re-reading the file or copying it for each worker.
      const bytes=workerData.deletions
      if(bytes instanceof SharedArrayBuffer&&bytes.byteLength===32+34*hintRows){
        const view=Buffer.from(bytes)
        if(require('./verify.cjs').sha(view)===hintsHash)hints=view
      }
      return hints
    }
    const fs=require('node:fs'),path=require('node:path')
    const file=path.join(__dirname,'deletions64.bin')
    const fd=fs.openSync(file,'r')
    try{
      const size=32+34*hintRows
      if(fs.fstatSync(fd).size!==size)return null
      const bytes=Buffer.from(new SharedArrayBuffer(size))
      if(fs.readSync(fd,bytes,0,size,0)!==size||bytes.toString('hex',0,32)!==archiveHash||
         require('./verify.cjs').sha(bytes)!==hintsHash)return null
      hints=bytes
    }finally{fs.closeSync(fd)}
  }catch{hints=null}
  return hints
}
function proposed(r,rank,R){
  if(!Number.isSafeInteger(r.id)||r.id<1||r.id>hintRows||R.length>15)return
  const data=deletionHints(),at=32+(r.id-1)*34
  if(!data||data.toString('hex',at,at+32)!==r.digest)return
  const packed=data.readUInt16LE(at+32),mask=packed&32767
  if(!mask||mask>=1<<R.length)return
  const first=prove(rank,R)
  if(!first)return
  const reason=packed&32768?'failed':'solvable'
  if(mask===(1<<R.length)-1)return {key:r.key,reason:first}
  const words=R.filter((_,i)=>mask&(1<<i))
  // A proposal only. Maintenance.finish verifies the resulting fact
  // with valid() and checks covers() before retiring its parent.
  return {key:JSON.stringify([rank,words]),reason}
}
function minimizeWords(rank,R){
  const first=prove(rank,R)
  if(!first)return
  let reason=first,words=R
  // Restart at the last word after a deletion, including when a previous
  // negative proof search may have been inconclusive.
  for(let i=words.length-1;i>=0&&words.length>1;i--){
    const next=words.slice();next.splice(i,1)
    const p=trial(rank,next)
    if(p){words=next;reason=p;i=words.length}
  }
  return {key:JSON.stringify([rank,words]),reason}
}
function arity(key,kind){
  const a=JSON.parse(key)
  return kind?(a.length-1)/4:a[1].length
}
function covers(small,big,kind){
  if(kind){
    const s=JSON.parse(small),b=JSON.parse(big)
    return native.refine(Int32Array.from(s),2,Int32Array.from(b))===1
  }
  const [r,S]=JSON.parse(small),[rank,R]=JSON.parse(big)
  if(rank!==r||S.length>=R.length)return false
  const set=new Set(R.map(w=>canonical(w)))
  return S.every(w=>set.has(canonical(w)))
}
function indexWord(key){
  const [rank,R]=JSON.parse(key)
  let w=R[0]
  for(const z of R)if(z.length>w.length)w=z
  return [rank,hashWord(canonical(w)),R.length]
}
function valid(r){
  if(!r||typeof r.key!=='string'||r.key.length>2048||digest(r.key,r.reason,r.origin)!==r.digest)return false
  if(r.kind===1)return r.reason==='pair'&&rule(JSON.parse(r.key))
  const t=system(r.key)
  return r.kind===0&&t&&prove(...t)===r.reason
}
// The public, standalone reducer always runs its normal proof search.
function reduce(r,raw=false){return minimize(r,raw,false)}
function minimize(r,raw,admission){
  if(!raw&&digest(r.key,r.reason,r.origin)!==r.digest)return
  if(r.kind===1){
    const a=JSON.parse(r.key)
    // Validate the scope before op 1 strips it for raw proposals. Op 1
    // itself verifies the original, including the scope requirement.
    if(!raw&&(r.reason!=='pair'||!Array.isArray(a)||a.length>73||
      !a.every(x=>Number.isSafeInteger(x)&&x>=0&&x<=36)||
      native.rule(Int32Array.from(a),2)<0))return
    const b=minimizePairs(a)
    if(!b)return
    return {key:JSON.stringify(b),reason:'pair'}
  }
  const t=system(r.key)
  if(!t)return
  return (admission&&!deepDeletion&&!raw&&r.kind===0&&proposed(r,...t))||minimizeWords(...t)
}
class Subsets {
  constructor(file,bits,ram,reads){
    this.reads=reads
    this.file=file;this.bits=bits
    this.view=ram?new View(ram):null
    this.tags=new Int32Array(1<<18)
    this.sqlBuckets=0
    if(!ram)this.open()
  }
  open(){
    if(this.db)return
    this.db=new DatabaseSync(this.file,{readOnly:true})
    this.db.exec('PRAGMA busy_timeout=1000;PRAGMA query_only=ON;PRAGMA cache_size=-3072')
    this.groups=this.db.prepare('SELECT f.key,f.kind,f.origin,f.reason,f.digest FROM reduce_words i CROSS JOIN facts f ON f.id=i.id WHERE i.rank=? AND i.word=? AND i.len<? AND f.kind=0 AND f.covered IS NULL ORDER BY i.len')
    this.pairs=this.db.prepare('SELECT key,kind,origin,reason,digest FROM facts INDEXED BY shape WHERE kind=1 AND tag=? AND scope IN (0,?) AND covered IS NULL')
  }
  *bucket(t,kind,scope,n){
    if(this.view){
      let complete=true
      for(const hit of this.view.candidates(t,kind,scope,n)){
        if(!hit){complete=false;break}
        yield hit
      }
      if(complete)return
    }
    if(this.reads)Atomics.add(this.reads,1,1n)
    ++this.sqlBuckets
    this.open()
    if(kind)yield* this.pairs.iterate(t,scope)
    else yield* this.groups.iterate(scope,t,n)
  }
  *options(row,data,words){
    if(row.kind){
      const a=data||JSON.parse(row.key)
      const n=native.refine(Int32Array.from(a),3,this.tags)
      if(n<0)return
      for(const tag of new Set(this.tags.subarray(0,n)))yield* this.bucket(tag,1,a[0])
    }else{
      const [rank,R]=data||JSON.parse(row.key)
      if(R.length<2)return
      const keys=words||R.map(w=>canonical(w))
      for(const h of new Set(Array.from(keys,hashWord)))yield* this.bucket(h,0,rank,R.length)
    }
  }
  search(row){
    if(digest(row.key,row.reason,row.origin)!==row.digest)return
    const a=row.kind?JSON.parse(row.key):system(row.key)
    if(!a||row.kind&&(!Array.isArray(a)||a.length<9||a.length>73||
       !a.every(x=>Number.isSafeInteger(x)&&x>=0&&x<=36)))return
    const words=row.kind?null:new Set(a[1].map(w=>canonical(w)))
    for(const s of this.options(row,a,words)){
      if(s.key===row.key)continue
      if(row.kind){
        // A structural test alone cannot authorize a retirement. Replay
        // both rules only after a proper candidate has actually embedded.
        if(!covers(s.key,row.key,1)||!valid(s))continue
        if(!rule(a))return
      }else{
        const t=system(s.key)
        if(!t||t[0]!==a[0]||t[1].length>=a[1].length||
           !t[1].every(w=>words.has(canonical(w)))||!valid(s))continue
      }
      return {key:s.key,reason:s.reason}
    }
    return null
  }
}
function archiveRow(i){
  const size=native.refine(Int32Array.of(i),4,pairBuffer)
  if(size<9)throw Error('Invalid archive ordinal '+i)
  const key=JSON.stringify(Array.from(pairBuffer.subarray(0,size)))
  return {key,reason:'pair',digest:digest(key,'pair','v4'),kind:1,origin:'v4',ordinal:i}
}
function serve(data){
  const {file,bits}=data
  const sub=new Subsets(file,bits,data.ram,data.reads)
  data.ram=null
  let archive=false,lastHint=-1
  parentPort.on('message',({lane,rows,revisit,blocks,pagesOnly,serial,deletions})=>{
    if(deletions)data.deletions=deletions
    if(blocks)sub.view?.extend(blocks)
    if(pagesOnly)return
    if(lane==='archive'&&!archive){
      archive=require('./archive.cjs').attach(native)
      if(!archive)throw Error('Archive disabled')
    }
    if((lane==='coverage'||lane==='archive')&&(serial===undefined||serial!==lastHint)){
      lastHint=serial
      native.hints(bits)
      if(data.pairShapes)native.refine(data.pairShapes,7,pairBuffer)
    }
    const results=[]
    for(const item of rows){
      const r=lane==='archive'?archiveRow(item):item
      // A child created by this reducer was already tested against
      // every single deletion. Still verify the key before indexing it.
      if(lane==='scan'&&r.source==='fixed63'&&(r.kind||!deepDeletion)){
        results.push(valid(r)?false:null);continue
      }
      const x=lane==='coverage'||revisit?sub.search(r):minimize(r,lane==='pending',lane==='scan')
      // A repeated archive search returns null when no shorter rule
      // covers this entry. Only undefined means the input was unproved.
      if(x==null){results.push(x===undefined?null:false);continue}
      if(lane==='archive'&&x.key===r.key){
        const earlier=sub.search(r)
        if(earlier){results.push({...earlier,original:r.key});continue}
      }
      if(x.key===r.key&&lane!=='pending')results.push(false)
      else results.push(lane==='archive'?{...x,original:r.key}:x)
    }
    parentPort.postMessage(results)
  })
}
if(workerData?.role==='reduce'&&require.main===module)serve(workerData)
module.exports={deletionHints,arity,covers,valid,indexWord,minimizePairs,minimizeWords,reduce,Subsets,archiveRow}
