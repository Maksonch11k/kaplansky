'use strict'
const fs=require('node:fs'),path=require('node:path')
const {DatabaseSync}=require('node:sqlite')
const {native}=require('../engine/backend.cjs')
const {sha,digest,system,prove,rule}=require('./verify.cjs')
const {Ram,View,hashWord,checked}=require('./ram.cjs')
const {Generalizer}=require('./generalize.cjs')
const {canonical}=require('./index.cjs')
const manifest=require('./knowledge.json')
const {Hot,reducedSQL}=require('./hot.cjs')
const bitWords=1<<19
// The filter suppresses pointless SQL lookups. A positive always needs
// the complete key or an exact embedding and independent verification.
function pairTag(a){return native.rule(Int32Array.from(a),2)}
function tag(rank,R){
  let h=2166136261
  const push=x=>{h=Math.imul(h^x,16777619)}
  push(rank);push(R.length)
  for(const w of R){push(w.length);for(const x of w)push(x)}
  return h&0x7fffffff
}
function mark(bits,t){
  const put=x=>{bits[(x&0xffffff)>>>5]|=1<<(x&31)}
  put(t);put(Math.imul(t^(t>>>16),0x9e3779b1))
}
function maybe(bits,t){
  const has=x=>bits[(x&0xffffff)>>>5]&(1<<(x&31))
  return !!(has(t)&&has(Math.imul(t^(t>>>16),0x9e3779b1)))
}
// Shared, monotone over-approximation for the pair minimizers.  A stale
// bit after rollback or retirement costs work but cannot create a proof.
function markShape(shapes,a){
  const count=(a.length-1)/4
  let rows=0,cols=0
  for(let i=1;i<a.length;i+=4){
    cols=Math.max(cols,a[i]+1,a[i+1]+1)
    rows=Math.max(rows,a[i+2]+1,a[i+3]+1)
  }
  if(count>=2&&count<=18&&rows>=2&&rows<=36&&cols>=2&&cols<=36)
    Atomics.or(shapes,rows*37+cols,1<<count)
}
function verified(r){
  if(!r||typeof r.key!=='string'||r.key.length>2048||!Number.isInteger(r.kind)||
     typeof r.origin!=='string'||r.origin.length>64||digest(r.key,r.reason,r.origin)!==r.digest)return false
  if(r.kind===1){
    try{return r.reason==='pair'&&rule(JSON.parse(r.key))}catch{return false}
  }
  const t=system(r.key)
  return !!t&&r.kind===0&&['failed','solvable'].includes(r.reason)&&prove(...t)===r.reason
}
function scoreCost(t){return Math.max(1,Math.min(5000,Math.round((performance.now()-t)*1000)))}
function anchor(rank,R){
  let w=R[0]
  for(const x of R)if(x.length>w.length)w=x
  return rank+':'+canonical(w)
}
class Knowledge {
  constructor(folder,install=false){
    this.file=path.join(folder,'knowledge.sqlite')
    const db=this.db=new DatabaseSync(this.file)
    db.exec(`PRAGMA busy_timeout=5000;PRAGMA journal_mode=WAL;PRAGMA synchronous=FULL;
      PRAGMA cache_size=-8192;
      CREATE TABLE IF NOT EXISTS facts(
        id INTEGER PRIMARY KEY, key TEXT UNIQUE NOT NULL, kind INTEGER NOT NULL,
        reason TEXT NOT NULL,origin TEXT NOT NULL,digest TEXT NOT NULL,
        tag INTEGER NOT NULL,scope INTEGER NOT NULL,us INTEGER NOT NULL,
        parents TEXT,anchor TEXT, hits INTEGER NOT NULL DEFAULT 0,
        cells INTEGER NOT NULL DEFAULT 0,score INTEGER NOT NULL DEFAULT 0);
      CREATE INDEX IF NOT EXISTS shape ON facts(kind,tag,scope);
      CREATE INDEX IF NOT EXISTS best ON facts(kind,score DESC,id DESC);
      CREATE INDEX IF NOT EXISTS subset ON facts(anchor,score DESC) WHERE anchor IS NOT NULL;
      CREATE INDEX IF NOT EXISTS ideas ON facts(kind,id DESC) WHERE parents IS NOT NULL;
      CREATE TABLE IF NOT EXISTS imports(hash TEXT PRIMARY KEY,rows INTEGER);
      CREATE TABLE IF NOT EXISTS rating_delta(id INTEGER PRIMARY KEY,hits INTEGER NOT NULL,cells INTEGER NOT NULL);
      CREATE TABLE IF NOT EXISTS totals(name TEXT PRIMARY KEY,value INTEGER NOT NULL);`)
    this.archiveHidden=new Int32Array(new SharedArrayBuffer(4*Math.ceil(383271/32)))
    this.reads=new BigInt64Array(new SharedArrayBuffer(16))
    this.changes=new Int32Array(new SharedArrayBuffer(8))
    require('./maintenance.cjs').install(this)
    this.insert=db.prepare('INSERT OR IGNORE INTO facts(key,kind,reason,origin,digest,tag,scope,us,parents,anchor) VALUES(?,?,?,?,?,?,?,?,?,?)')
    this.has=db.prepare('SELECT 1 FROM facts WHERE key=?')
    // Keep hot random writes to the facts table and its score index
    // out of most search commits. Each increment still enters this WAL
    // together with its totals. Only the ranking order can lag.
    this.ratingMeta=db.prepare('SELECT id,us,origin,parents IS NOT NULL AS general FROM facts WHERE key=?')
    this.ratingAdd=db.prepare('INSERT INTO rating_delta VALUES(?,?,?) ON CONFLICT(id) DO UPDATE SET hits=hits+excluded.hits,cells=cells+excluded.cells')
    this.ratingRows=db.prepare('SELECT f.key,d.hits,d.cells FROM rating_delta d LEFT JOIN facts f ON f.id=d.id')
    this.credit=db.prepare('UPDATE facts SET hits=hits+?,cells=cells+?,score=score+?*(100+us)+? WHERE key=? RETURNING kind,us,origin,parents IS NOT NULL AS general,id,score,reason,digest,covered')
    this.add=db.prepare('INSERT INTO totals VALUES(?,?) ON CONFLICT(name) DO UPDATE SET value=value+excluded.value')
    this.bits=new Int32Array(new SharedArrayBuffer(4*bitWords))
    // Distinct tag domains. Millions of equation keys would saturate
    // the sparse shape filter and force repeated JS / SQLite calls.
    this.pairBits=new Int32Array(new SharedArrayBuffer(4*bitWords))
    this.recentConflicts=new Set()
    this.pairShapes=new Int32Array(new SharedArrayBuffer(4*37*37))
    this.miner=new Generalizer(Infinity)
    if(install&&native?.rule)this.bootstrap()
    this.stats=Object.fromEntries(db.prepare('SELECT * FROM totals').all().map(row=>[row.name,row.value]))
    if(db.prepare('SELECT 1 FROM rating_delta LIMIT 1').get()){
      this.ratingDue=1
      this.flushRatings()
    }
    this.ram=new Ram()
    const select=this.ram.disabled?'NULL AS id,CASE WHEN kind=1 THEN key END AS key,kind,NULL AS reason,NULL AS origin,NULL AS digest,tag,NULL AS scope,NULL AS anchor':'id,key,kind,reason,origin,digest,tag,scope,anchor'
    // Avoid materializing column-name maps in SQLite for every startup
    // record. The fallback covers Node builds without array mode.
    function rows(query){
      const stmt=db.prepare(query)
      if(stmt.setReturnArrays){
        stmt.setReturnArrays(true)
        return stmt.iterate()
      }
      return (function*(){for(const row of stmt.iterate())yield Object.values(row)})()
    }
    const groups=this.ram.disabled?null:rows('SELECT id,rank,word,len FROM reduce_words ORDER BY id')
    try{
      let group=groups?.next().value
      const match={}
      for(const row of rows('SELECT '+select+' FROM live_facts ORDER BY id')){
        const [id,key,kind,reason,origin,digest,tag,scope,anchor]=row
        mark(this.bits,tag)
        if(kind===1){mark(this.pairBits,tag);markShape(this.pairShapes,JSON.parse(key))}
        if(this.ram.disabled)continue
        while(group&&group[0]<id)group=groups.next().value
        if(group&&group[0]===id){
          match.rank=group[1];match.word=group[2];match.len=group[3]
          this.ram.push(key,kind,reason,origin,digest,tag,scope,anchor,false,match)
        }else this.ram.push(key,kind,reason,origin,digest,tag,scope,anchor)
      }
    }finally{groups?.return()}
  }
  lesson(last){
    if(!native?.teach)return
    this.hot??=new Hot(this.db)
    return this.hot.snapshot(last)
  }
  share(){return {file:this.file,bits:this.bits,pairBits:this.pairBits,reads:this.reads,ram:this.ram.share(),lesson:this.lesson(),changes:this.changes,archiveHidden:this.archiveHidden}}
  write(key,reason,origin,us,parents,t,short=false){
    const kind=+(reason==='pair')
    const hash=kind?pairTag(t):tag(...t)
    const lookup=!kind&&(parents||short)?anchor(...t):null
    if(!this.insert.run(key,kind,reason,origin,digest(key,reason,origin),hash,kind?t[0]:0,
      us,parents?JSON.stringify(parents):null,lookup).changes)return false
    mark(this.bits,hash)
    if(kind){mark(this.pairBits,hash);markShape(this.pairShapes,t)}
    return true
  }
  bootstrap(){
    const db=this.db
    if(db.prepare('SELECT 1 FROM imports WHERE hash=?').get(manifest.sha))return
    const raw=fs.readFileSync(path.join(__dirname,'knowledge.gz'))
    if(sha(raw)!==manifest.sha)throw Error('Damaged historical proofs')
    const buf=require('node:zlib').gunzipSync(raw)
    db.exec('BEGIN IMMEDIATE')
    try{
      let seen=0,start=0,end
      while(start<buf.length){
        end=buf.indexOf(10,start)
        if(end<0)end=buf.length
        const [key,reason,origin,us,parents]=JSON.parse(buf.toString('utf8',start,end))
        // The build script proved each imported entry. Nothing from this
        // table can reach pruning without another proof on the consumer.
        if(this.write(key,reason,origin,us,parents,JSON.parse(key))){
          this.add.run(reason==='pair'?'pairs':'systems',1)
          this.add.run('imported',1)
          if(parents)this.add.run('general',1)
        }
        ++seen;start=end+1
      }
      if(seen!==manifest.total)throw Error('Incomplete historical proofs')
      db.prepare('INSERT INTO imports VALUES(?,?)').run(manifest.sha,seen)
      db.exec('COMMIT')
    }catch(e){db.exec('ROLLBACK');throw e}
  }
  builtin(series){
    const hash='builtin-v1'
    if(this.db.prepare('SELECT 1 FROM imports WHERE hash=?').get(hash))return
    this.apply('history',series,[],[],false)
    this.db.prepare('INSERT INTO imports VALUES(?,?)').run(hash,series.length)
  }
  // Limit RAM only. Keep hot entries, generalized implications and a
  // rotating set of recent examples; every other proof remains indexed.
  warm(fn){
    const q=this.db.prepare('SELECT * FROM live_facts WHERE kind=? ORDER BY score DESC,id DESC LIMIT ?')
    const g=this.db.prepare('SELECT * FROM live_facts WHERE kind=? AND parents IS NOT NULL ORDER BY id DESC LIMIT 256')
    const newest=this.db.prepare('SELECT * FROM live_facts ORDER BY id DESC LIMIT 384')
    const rows=[...q.all(0,320),...q.all(1,640),...g.all(0),...g.all(1),...newest.all()]
    const seen=new Set()
    for(const r of rows.reverse())if(!seen.has(r.id)){
      seen.add(r.id)
      if(!verified(r))continue
      this.miner.add(r.key,r.kind,{left:0})
      fn(r.key,r.reason,r.origin)
    }
  }
  flushRatings(){
    if(this.ratingDue)this.apply('',[],[],[],false)
  }
  apply(origin,systems,pairs,usage=[],mine=true,pending=[],running=false){
    const out={systems:0,pairs:0,general:0,attempts:0,uses:0,across:0,generalHits:0,weight:0,cells:0}
    const fresh=[],budget={left:Infinity}
    const initial=this.miner.trials
    const scores=[]
    let queued=0
    const defer=running&&((this.stats.systems||0)+(this.stats.pairs||0)>=10000)
    const buffered=defer||!!this.ratingDue
    const flush=buffered&&(!defer||this.ratingDue&&performance.now()>=this.ratingDue||
      (this.ratingCount||0)+usage.length>=2048)
    if(!flush&&!systems.length&&!pairs.length&&!usage.length&&!pending.length)return {out,fresh}
    const admit=(key,reason,source,parents=null,measured=0)=>{
      if(typeof key!=='string'||key.length>2048||typeof source!=='string'||source.length>64||
         !['solvable','failed','pair'].includes(reason)||this.has.get(key))return
      const kind=+(reason==='pair')
      const at=performance.now()
      let t
      if(kind){
        try{t=JSON.parse(key)}catch{return}
        if(JSON.stringify(t)!==key||!rule(t))return
      }else{
        t=system(key)
        if(!t)return
        const result=prove(...t)
        if(!result)return
        reason=result
      }
      const elapsed=measured>0?Math.min(5000,measured):scoreCost(at)
      if(!this.write(key,reason,source,elapsed,parents,t))return
      ++out[kind?'pairs':'systems']
      if(parents)++out.general
      fresh.push([key,reason,source,parents])
      if(mine&&!parents){
        const p=this.miner.add(key,kind,budget)
        if(p)admit(p.key,p.reason,source,p.parents.map(sha))
      }
    }
    const db=this.db
    db.exec('BEGIN IMMEDIATE')
    try{
      // Exact keys, including scope. The reducer is a pure function of
      // the submitted pairs. Forgetting a key merely repeats an attempt.
      for(const key of pending)if(!this.recentConflicts.has(key))queued+=this.enqueue.run(key,origin).changes
      for(const row of pairs)admit(JSON.stringify(row),'pair',origin)
      for(const [key,reason,label,measured] of systems)admit(key,reason,label,null,measured)
      for(const [key,hits,cells,pair] of usage){
        if(!Number.isSafeInteger(hits)||hits<1||!Number.isSafeInteger(cells)||cells<0)continue
        // Archive matches may never have passed through the learning queue.
        if(pair&&!this.has.get(key))admit(key,'pair','v4')
        const r=buffered?this.ratingMeta.get(key):this.credit.get(hits,cells,hits,cells,key)
        if(!r)continue
        if(buffered)this.ratingAdd.run(r.id,hits,cells)
        else if(this.hot&&!r.kind)scores.push([key,r])
        out.uses+=hits
        if(r.origin!==origin&&r.origin!=='v4'&&r.origin!=='history')out.across+=hits
        if(r.general)out.generalHits+=hits
        out.weight+=hits*r.us;out.cells+=cells
      }
      if(flush){
        for(const {key,hits,cells} of this.ratingRows.all()){
          const r=this.credit.get(hits,cells,hits,cells,key)
          if(!r)throw Error('Missing fact for rating delta')
          if(this.hot&&!r.kind)scores.push([key,r])
        }
        db.exec('DELETE FROM rating_delta')
      }
      out.attempts=this.miner.trials-initial
      for(const [k,v] of Object.entries(out))if(v)this.add.run(k,v)
      db.exec('COMMIT')
    }catch(e){db.exec('ROLLBACK');throw e}
    if(flush)this.ratingDue=this.ratingCount=0
    else if(defer&&out.uses){
      this.ratingCount=(this.ratingCount||0)+usage.length
      if(!this.ratingDue)this.ratingDue=performance.now()+2000
    }
    this.pendingCount+=queued
    for(const [key,r] of scores)this.hot.credit(key,r)
    for(const [key,reason,source,parents] of fresh){
      if(this.hot&&reason!=='pair')this.hot.add(key,parents)
      if(this.ram.disabled)continue
      const t=JSON.parse(key),kind=+(reason==='pair')
      this.ram.push(key,kind,reason,source,digest(key,reason,source),kind?pairTag(t):tag(...t),
        kind?t[0]:0,!kind&&parents?anchor(...t):null,true)
    }
    for(const [k,v] of Object.entries(out))this.stats[k]=(this.stats[k]||0)+v
    return {out,fresh}
  }
  info(){
    return {systems:0,pairs:0,general:0,uses:0,across:0,generalHits:0,weight:0,cells:0,
      imported:0,attempts:0,...this.stats,ram:{...this.ram.info(),
        sqlSearch:Number(Atomics.load(this.reads,0)),sqlCoverage:Number(Atomics.load(this.reads,1))},archive:process.env.KAP_DISABLE_ARCHIVE==='1'?0:383271}
  }
  leaders(){
    this.flushRatings()
    return [0,1].flatMap(k=>this.db.prepare('SELECT kind,key,reason,origin,hits,cells,us,score,parents FROM live_facts WHERE kind=? AND score>0 ORDER BY score DESC,id DESC LIMIT 10').all(k))
  }
  close(){try{this.flushRatings()}finally{this.ram.close();this.db.close()}}
}
// Each thread reads only requested keys. No write transactions here.
class Reader {
  constructor({file,bits,pairBits,ram,changes,archiveHidden,lesson,reads}){
    this.pairBits=pairBits
    this.reads=reads
    this.changes=changes
    this.archiveHidden=archiveHidden
    this.revision=changes?Atomics.load(changes,0):-1
    if(archiveHidden&&Atomics.load(changes,1))native.refine(archiveHidden,5,new Int32Array())
    this.view=ram?new View(ram):null
    this.epoch=ram?Atomics.load(ram.status,1)>>>12:0
    this.file=file;this.sqlReads=0
    this.bits=bits
    this.cache=new Map()
    this.loads=new Set()
    if(native?.hints)this.updateHints()
    this.keys=[]
    if(native?.teach){
      if(!lesson){this.open();lesson=new Hot(this.db).snapshot()}
      this.install(lesson)
    }
    this.refresh()
  }
  open(){
    if(this.db)return
    this.db=new DatabaseSync(this.file,{readOnly:true})
    this.db.exec('PRAGMA busy_timeout=1000;PRAGMA cache_size=-2048;PRAGMA query_only=ON')
    this.exact=this.db.prepare('SELECT * FROM live_facts WHERE key=? AND kind=0')
    this.shape=this.db.prepare('SELECT * FROM facts INDEXED BY shape WHERE covered IS NULL AND kind=1 AND tag=? AND scope IN (0,?) ORDER BY score DESC,id DESC LIMIT 16')
    this.sub=this.db.prepare('SELECT * FROM live_facts WHERE anchor=? ORDER BY score DESC LIMIT 8')
  }
  query(name,...args){
    if(this.reads)Atomics.add(this.reads,0,1n)
    ++this.sqlReads
    this.open()
    return name==='exact'?this.exact.get(...args):this[name].all(...args)
  }
  install(lesson){
    // Native re-proves each entry. IDs change only at slice boundaries.
    if((native.prepareLessons||native.teach)(lesson.words)<0)throw Error('Lemma registration failed')
    this.keys=lesson.keys
  }
  updateHints(){
    native.hints(this.bits)
    if(this.pairBits)native.refine(this.pairBits,8,new Int32Array())
  }
  refresh(blocks,lesson){
    if(lesson)this.install(lesson)
    if(this.changes){
      const rev=Atomics.load(this.changes,0)
      if(this.revision!==rev){
        this.revision=rev
        this.loads.clear();this.cache.clear()
        if(Atomics.load(this.changes,1))native.refine(this.archiveHidden,5,new Int32Array())
        this.dirty=true
      }
      const now=performance.now()
      if(this.dirty&&(!this.nextHint||now>=this.nextHint)){
        this.updateHints();this.nextHint=now+1000;this.dirty=false
      }
    }
    if(!this.view)return
    if(blocks)this.view.extend(blocks)
    if(Atomics.load(this.view.status,0)){this.view=null;return}
    const epoch=Atomics.load(this.view.status,1)>>>12
    if(epoch!==this.epoch){
      this.updateHints();this.epoch=epoch
      this.loads.clear();this.cache.clear()
    }
  }
  load(t,n){
    // Avoid re-proving the same collision bucket on every DFS visit.
    if(this.loads.has(t))return 0
    if(this.loads.size>=4096)this.loads.clear()
    this.loads.add(t)
    let loaded=0
    for(const r of this.view?.find(t,1,n)??this.query('shape',t,n)){
      if(r.reason!=='pair'||r.key.length>300||digest(r.key,r.reason,r.origin)!==r.digest)continue
      // rule(...,1) validates every cell and re-proves before installing.
      try{
        const p=JSON.parse(r.key)
        if(Array.isArray(p)&&p.every(x=>Number.isInteger(x)&&x>=0&&x<=36))
          loaded+=native.rule(Int32Array.from(p),1)
      }catch{}
    }
    return loaded
  }
  get(key,rank,R){
    if(key.length>2048||!maybe(this.bits,tag(rank,R)))return
    const rows=this.view?.find(tag(rank,R),0,0,key)
    const r=rows?rows[0]:this.query('exact',key)
    if(checked(r,verified))return [r.reason,r.origin,key]
  }
  subset(rank,R){
    if(rank>3||R.length<2||R.length>10||R.some(w=>w.length>48))return
    const set=new Set(R.map(w=>canonical(w)))
    for(const word of set){
      const k=rank+':'+word
      let list=this.cache.get(k)
      if(!list){
        list=[]
        for(const row of this.view?.find(hashWord(word),2)??this.query('sub',k)){
          if(!checked(row,verified))continue
          const [r,words]=JSON.parse(row.key)
          if(r===rank)list.push({words:words.map(w=>canonical(w)),hit:[row.reason,row.origin,row.key]})
        }
        if(this.cache.size>=2048)this.cache.delete(this.cache.keys().next().value)
        this.cache.set(k,list)
      }
      for(const row of list)if(row.words.every(w=>set.has(w)))return row.hit
    }
  }
  close(){this.db?.close()}
}
module.exports={Knowledge,Reader,reducedSQL,bitWords,verified,tag,mark,maybe,pairTag,anchor}
