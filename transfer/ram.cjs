'use strict'
// One writer, shared readers. A record is never overwritten or reused.
// A page slot can be reused only with a new buffer and a new generation.
// Readers holding an old buffer take the SQLite path on a generation miss.
const os=require('node:os')
const {Buffer}=require('node:buffer')
const pageBytes=1<<21,words=pageBytes/4,header=9,maxPages=8180
const make=n=>new Int32Array(new SharedArrayBuffer(n*4))
function limit(mode){
  if(mode==='off')return 0
  if(mode==='full')return Infinity
  if(/^\d+$/.test(mode))return Math.min(Number(mode),16352)
  const free=Math.min(os.freemem(),process.availableMemory?.()??Infinity)/1048576
  return Math.max(0,Math.min(16352,Math.floor((free-896)*0.45)))
}
function hashWord(s){
  let x=2166136261
  for(let i=0;i<s.length;++i)x=Math.imul(x^s.charCodeAt(i),16777619)
  return x>>>0
}
function page(buf,id){
  return buf?{i:new Int32Array(buf),b:Buffer.from(buf),id,end:1,dead:0}:null
}
// A negative scope marks the word chain. Bit zero denotes a short
// lookup anchor. The other bits (if present) encode rank and arity for
// complete coverage, including entries without a short lookup anchor.
const groupCode=(rank,n,anchor)=>-2*(rank*4096+n)-Number(anchor)
const anchorHash=s=>hashWord(s.slice(s.indexOf(':')+1))
const atOf=ref=>ref&(words-1)
const slotOf=ref=>Math.floor(ref/words)
const length=n=>header+8+Math.ceil(n/4)
const read=(p,off)=>{
  const at=(off+header)*4
  return JSON.parse(p.b.toString('utf8',at+32,at+32+p.i[off+3]))
}
class Ram {
  constructor(mode=process.env.KAP_KNOWLEDGE_RAM||'full'){
    this.limit=limit(mode)
    this.mode=mode==='full'||mode==='auto'||mode==='off'?mode:'manual'
    this.blocks=[];this.pages=[];this.count=0;this.bytes=0;this.tail=-1
    this.hidden=0;this.holes=0;this.live=0;this.serial=0;this.free=[]
    this.retired=0;this.moved=0;this.active=null;this.task=null
    if(this.limit<12){this.disabled=true;return}
    const heads=this.heads=make(this.limit>=512?1<<21:1<<19)
    this.sub=make(this.limit>=512?1<<20:1<<16);this.status=make(2);this.versions=make(maxPages)
    this.base=this.bytes=heads.byteLength+this.sub.byteLength+this.status.byteLength+this.versions.byteLength
  }
  close(){
    this.closed=true
    if(this.task)clearImmediate(this.task)
    this.task=null;this.onRelease=null
  }
  fallback(){
    if(this.status)Atomics.store(this.status,0,1)
    this.disabled=true;this.active=null
    this.pages.length=0;this.blocks.length=0;this.free.length=0
    this.live=this.holes=0;this.tail=-1;this.bytes=this.base||0
    ++this.serial
    this.onRelease?.()
  }
  // Managed by the coordinator. Only it uses reverse links (offsets 7,8).
  // Readers traverse the forward links (0,5) with atomic loads.
  reserve(size){
    let idx=this.tail,p=this.pages[idx]
    if(!p||p.end+size>words){
      if(this.bytes+pageBytes>this.limit*1048576||this.serial>=0x7ffffff0)return 0
      let buf
      try{buf=new SharedArrayBuffer(pageBytes)}catch{return 0}
      idx=this.free.pop()??this.pages.length
      if(idx>=maxPages)return 0
      this.tail=idx
      this.blocks[idx]=buf
      this.pages[idx]=p=page(buf,++this.serial)
      Atomics.store(this.versions,idx,this.serial)
      this.bytes+=pageBytes
    }
    const off=p.end
    p.end+=size
    return idx*words+off
  }
  // Replace a single reference in either chain, without changing its order.
  // The retired record's outgoing references remain safe for earlier readers.
  link(heads,slot,prev,next,ref,second){
    if(next){
      const p=this.pages[slotOf(next)]
      p.i[atOf(next)+(second?8:7)]=ref||prev
    }
    if(!prev)Atomics.store(heads,slot,ref||next)
    else Atomics.store(this.pages[slotOf(prev)].i,atOf(prev)+(second?5:0),ref||next)
  }
  replace(p,off,ref){
    const i=p.i,slot=(i[off+1]>>>1)&(this.heads.length-1)
    this.link(this.heads,slot,i[off+7]>>>0,i[off]>>>0,ref,false)
    if(i[off+2]<0)this.link(this.sub,i[off+6]&(this.sub.length-1),i[off+8]>>>0,i[off+5]>>>0,ref,true)
  }
  // Link a newly scanned equation to its longest word. The writer is
  // the sole owner of both reverse links. Publish the chain head last.
  indexWord(key,t,rank,h,n){
    if(this.disabled)return
    for(let ref=Atomics.load(this.heads,t&(this.heads.length-1))>>>0;ref;){
      const p=this.pages[slotOf(ref)],off=atOf(ref),i=p.i
      if(i[off+1]===(t<<1)&&read(p,off)[0]===key){
        const code=Atomics.load(i,off+2)
        if(code< -1)return
        Atomics.store(i,off+2,groupCode(rank,n,code===-1))
        if(code===0)this.attach(i,off,ref,h)
        return
      }
      ref=i[off]>>>0
    }
  }
  attach(i,off,ref,h){
    const a=h&(this.sub.length-1)
    const next=Atomics.load(this.sub,a)>>>0
    i[off+5]=next;i[off+6]=h
    this.link(this.sub,a,0,next,ref,true)
  }
  push(key,kind,reason,origin,digest,tag,scope,anchor,checked=false,group=null){
    if(this.disabled)return
    if(typeof key!=='string'||key.length>2048||!Number.isInteger(tag))return this.fallback()
    // Store the digest as 32 bytes, not a 64-character hexadecimal string.
    const value=JSON.stringify([key,reason,origin])
    const bytes=Buffer.byteLength(value),size=length(bytes)
    const ref=this.reserve(size)
    if(!ref)return this.fallback()
    const {i,b}=this.pages[slotOf(ref)],off=atOf(ref)
    const slot=tag&(this.heads.length-1),at=4*(off+header)
    const next=Atomics.load(this.heads,slot)>>>0
    i[off]=next;i[off+1]=(tag<<1)|kind;i[off+2]=anchor?-1:scope;i[off+3]=bytes
    i[off+4]=typeof digest==='string'&&digest.length===64&&b.write(digest,at,32,'hex')===32?+checked:2
    b.write(value,at+32,bytes,'utf8')
    if(group&&!kind){
      i[off+2]=groupCode(group.rank,group.len,!!anchor)
      this.attach(i,off,ref,group.word)
    }else if(anchor)this.attach(i,off,ref,anchorHash(anchor))
    this.link(this.heads,slot,0,next,ref,false)
    this.live+=size*4
    Atomics.store(this.status,1,++this.count)
  }
  share(){
    return this.disabled?null:{heads:this.heads,sub:this.sub,status:this.status,blocks:this.blocks.slice(),
      versions:this.versions,ids:Array.from(this.versions.subarray(0,this.blocks.length))}
  }
  delta(last){
    if(last===this.serial)return
    if(this.disabled)return {disabled:true}
    const slots=[]
    for(let i=0;i<this.blocks.length;i++){
      const id=Atomics.load(this.versions,i)
      if(id>last)slots.push([i,id,this.blocks[i]])
    }
    return {slots}
  }
  hide(key,t,kind){
    if(this.disabled)return
    for(let ref=Atomics.load(this.heads,t&(this.heads.length-1))>>>0;ref;){
      const idx=slotOf(ref),p=this.pages[idx],off=atOf(ref),i=p.i
      ref=i[off]>>>0
      if(i[off+1]!==((t<<1)|kind)||read(p,off)[0]!==key)continue
      if(Atomics.exchange(i,off+4,3)===3)return
      this.replace(p,off,0)
      const bytes=4*length(i[off+3])
      p.dead+=bytes;this.holes+=bytes;this.live-=bytes;++this.hidden
      if(p.dead===4*(p.end-1))this.release(idx)
      if(this.holes>=pageBytes)this.schedule()
      return
    }
  }
  release(idx){
    const p=this.pages[idx]
    if(this.active?.idx===idx)this.active=null
    if(this.tail===idx)this.tail=-1
    this.holes-=p.dead
    Atomics.store(this.versions,idx,++this.serial)
    this.blocks[idx]=this.pages[idx]=null
    this.free.push(idx)
    this.bytes-=pageBytes;++this.retired
    this.onRelease?.()
  }
  // Evacuate the page with the most discarded data. Copy only live
  // records, not the whole index. Each commit moves a bounded amount
  // of data and never calls into JS user code while links are changing.
  victim(){
    if(this.holes<pageBytes)return null
    let best=-1,dead=0
    for(let i=0;i<this.pages.length;i++){
      const p=this.pages[i]
      if(p&&i!==this.tail&&p.dead>dead){dead=p.dead;best=i}
    }
    if(best===-1)return null
    const p=this.pages[best],tail=this.pages[this.tail]
    const space=tail?(words-tail.end)*4:0
    if(space<4*(p.end-1)-dead&&this.bytes+pageBytes>this.limit*1048576)return null
    return {idx:best,at:1}
  }
  compactStep(budget=512){
    if(this.disabled||this.closed)return false
    const job=this.active??=this.victim()
    if(!job)return false
    const p=this.pages[job.idx],i=p.i
    for(let j=0;j<budget&&job.at<p.end;++j){
      const off=job.at,n=length(i[off+3])
      const state=Atomics.load(i,off+4)
      if(state!==3){
        const ref=this.reserve(n)
        if(!ref)return false
        const dst=this.pages[slotOf(ref)],at=atOf(ref),d=dst.i
        // Status may be updated concurrently by a verifier. Losing an
        // in-flight verification can only require rechecking it later.
        d[at]=i[off];d[at+1]=i[off+1];d[at+2]=i[off+2];d[at+3]=i[off+3];d[at+4]=state
        d[at+5]=i[off+5];d[at+6]=i[off+6];d[at+7]=i[off+7];d[at+8]=i[off+8]
        p.b.copy(dst.b,(at+header)*4,(off+header)*4,(off+n)*4)
        this.replace(p,off,ref)
        this.moved+=4*n
      }
      job.at+=n
    }
    if(job.at===p.end)this.release(job.idx)
    return this.active!==null||this.holes>=pageBytes
  }
  schedule(){
    if(this.task||this.closed||this.disabled)return
    this.task=setImmediate(()=>{
      this.task=null
      if(this.compactStep())this.schedule()
    })
    this.task.unref?.()
  }
  info(){
    return {mode:this.mode,full:!this.disabled,records:this.disabled?0:this.count-this.hidden,
      bytes:this.bytes,limitMiB:Number.isFinite(this.limit)?this.limit:null,liveBytes:this.live,deadBytes:this.holes,
      movedBytes:this.moved,pagesRetired:this.retired,pageBytes,compacting:!!this.active}
  }
}
class View {
  constructor({heads,sub,status,blocks,versions,ids}){
    this.heads=heads;this.sub=sub;this.status=status;this.versions=versions
    this.pages=blocks.map((b,i)=>page(b,ids[i]))
  }
  extend(blocks){
    if(!blocks)return
    if(blocks.disabled){this.pages.length=0;return}
    if(blocks.slots){
      for(const [idx,id,b] of blocks.slots)this.pages[idx]=page(b,id)
      return
    }
    // Append-only test clients. Recycled slots use the versioned delta.
    for(const b of blocks)this.pages.push(page(b,Atomics.load(this.versions,this.pages.length)))
  }
  // The minimizers need every candidate, without the search cache's
  // 16 / 8 item limits. Never treat an unpublished generation as empty.
  *candidates(t,kind,scope,n){
    if(Atomics.load(this.status,0)){yield null;return}
    const heads=kind?this.heads:this.sub
    for(let ref=Atomics.load(heads,t&(heads.length-1))>>>0;ref;){
      const idx=slotOf(ref),p=this.pages[idx]
      if(!p||Atomics.load(this.versions,idx)!==p.id){yield null;return}
      const {i,b}=p,off=atOf(ref)
      ref=Atomics.load(i,off+(kind?0:5))>>>0
      if(kind){
        if(i[off+1]!==((t<<1)|1)||i[off+2]&&i[off+2]!==scope)continue
      }else{
        if(i[off+6]!== (t|0))continue
        const code=(-Atomics.load(i,off+2))>>>1
        if((code>>>12)!==scope||(code&4095)>=n)continue
      }
      if(Atomics.load(i,off+4)>=2)continue
      const [key,reason,origin]=read(p,off),at=(off+header)*4
      yield {key,reason,origin,kind,digest:b.toString('hex',at,at+32)}
    }
  }
  // Acquire the link before checking the page's generation. Even if
  // a writer retires this page next, our local buffer remains valid.
  // Never dereference a new offset in a buffer of an earlier generation.
  find(t,kind,scope=0,key=null){
    if(Atomics.load(this.status,0))return null
    const subset=kind===2
    const heads=subset?this.sub:this.heads,skip=subset?5:0
    const rows=[]
    for(let ref=Atomics.load(heads,t&(heads.length-1))>>>0;ref;){
      const idx=slotOf(ref),p=this.pages[idx]
      if(!p||Atomics.load(this.versions,idx)!==p.id)return null
      const {i,b}=p,off=atOf(ref)
      ref=Atomics.load(i,off+skip)>>>0
      if(subset?i[off+6]!== (t|0):i[off+1]!==((t<<1)|kind))continue
      if(subset&&!(Atomics.load(i,off+2)&1))continue
      if(kind===1&&i[off+2]&&i[off+2]!==scope)continue
      if(Atomics.load(i,off+4)>=2)continue
      const [k,reason,origin]=read(p,off)
      if(key!==null&&key!==k)continue
      const at=(off+header)*4,digest=b.toString('hex',at,at+32)
      rows.push({key:k,kind:subset?0:kind,reason,origin,digest,i,status:off+4})
      if(rows.length===(kind===0?1:kind===1?16:8))break
    }
    return rows
  }
}
function checked(row,verify){
  if(!row)return false
  if(!row.i)return verify(row)
  const status=Atomics.load(row.i,row.status)
  if(status===1)return true
  if(status>=2)return false
  const ok=verify(row)
  return Atomics.compareExchange(row.i,row.status,0,ok?1:2)!==3&&ok
}
module.exports={Ram,View,hashWord,checked}
