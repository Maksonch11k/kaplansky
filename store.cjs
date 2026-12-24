'use strict'
const fs=require('node:fs')
const path=require('node:path')
const {createHash}=require('node:crypto')
const {checkTask}=require('./parts.cjs')
const {DatabaseSync,backup}=require('node:sqlite')
const {solveRelations}=require('./engine/index.cjs')

const sha=s=>createHash('sha256').update(s).digest('hex')
const files=['engine/bouquet.cjs','engine/last.cjs','engine/cycles4.cjs','engine/cycles.cjs','engine/turbo.cjs','engine/bfs.cjs','engine/plan.cjs','engine/backend.cjs','engine/state.cjs','native/kap_engine.hpp','native/siblings.hpp','native/collect.hpp','native/layers.hpp','native/differences.hpp','native/basis_moves.hpp','native/filters.hpp','native/aliases.hpp','native/shifts.hpp','native/recheck.hpp','native/orbits.hpp','native/prepair.hpp','native/modular.hpp','native/cubic.hpp','native/cubic_data.hpp','native/map_state.hpp','native/residual.hpp','native/coverage.hpp','native/charts.hpp','native/tail.hpp','native/packing.hpp','native/tail_cosets.hpp','native/star.hpp','native/normal.hpp','native/polynomial.hpp','native/polynomial_data.hpp','native/relation_data.hpp','native/nogoods.hpp','native/lemmas.hpp','native/walk.hpp','native/addon.cpp','parts.cjs','jobs.cjs','store.cjs','engine/counts.cjs','engine/index.cjs','engine/coordinates.cjs','engine/group.cjs','engine/roots.cjs','engine/openings.cjs',
  'large.cjs','worker.cjs','wal.cjs','transfer/index.cjs','transfer/archive.cjs','transfer/generalize.cjs','transfer/ram.cjs','transfer/hot.cjs','transfer/knowledge.cjs','transfer/verify.cjs','transfer/reduce.cjs','transfer/maintenance.cjs']
for(const name of fs.readdirSync(path.join(__dirname,'native')).sort())
  if(name.endsWith('63.hpp')||name.endsWith('64.hpp')||name.endsWith('65.hpp')||name==='gaps65_data.hpp')files.push('native/'+name)
files.push('engine/frontier72.cjs','engine/progress7.cjs','engine/links7.cjs','engine/shifts7.cjs','engine/profile7.cjs','engine/proof7.cjs','engine/hierarchy7.cjs','engine/dense67.cjs','engine/cores67.cjs','native/dense67.hpp','native/cosets72.hpp','native/blocks73.hpp','native/learning67.hpp','native/apply74.hpp','native/iso66.hpp','native/bridge66.c','build.cjs')
for(const name of fs.readdirSync(path.join(__dirname,'native','nauty')).sort())
  if(/\.[ch]$/.test(name))files.push('native/nauty/'+name)
const version=sha('turbo:v72:'+(process.env.KAP_FRONTIER||'auto')+':'+(process.env.KAP_TREE7||'auto')+':'+(require('./engine/turbo.cjs').denseEnabled?'dense:':'stars:')+(require('./engine/turbo.cjs').isoEnabled?'iso:':'classic:')+(process.env.KAP_ENUMERATE==='1'?'enumerate:':'bounds:')+files.map(f=>sha(fs.readFileSync(path.join(__dirname,f)))).join(':'))
const compatible=v=>v===version||require('./package.json').compatibleCheckpoints?.[version]?.includes(v)===true
const maxMemo=24000
// These rules are separate from the presentation memo. Store the complete
// premises. A checksum, shape hash or matching version is never a proof.
const maxRules=2048
function verifiedRule(rule){
  if(!Array.isArray(rule)||rule.length<9||rule.length>73||rule.length%4!==1||
     !rule.every(x=>Number.isInteger(x)&&x>=0&&x<=36))return false
  return require('./engine/backend.cjs').native?.rule?.(Int32Array.from(rule),0)===1
}
function verifiedMemo({key,reason,origin,digest}){
  if(typeof key!=='string'||key.length>2048||typeof origin!=='string'||origin.length>64||
     !['failed','solvable'].includes(reason)||sha(JSON.stringify([key,reason,origin]))!==digest)return false
  try{
    const [rank,R]=JSON.parse(key)
    return Number.isSafeInteger(rank)&&rank>=2&&rank<=128&&
      JSON.stringify([rank,R])===key&&solveRelations(rank,R)===reason
  }catch{return false}
}
function check(r){
  if(r.version===version && r.groups && r.groups.list.some(b=>!Number.isSafeInteger(b.closed)||b.finished<b.closed||b.extra<0))
    throw Error('Повреждены итоги ветвей')
  for(const t of r.tasks)checkTask(t)
  const valid=k=>Number.isSafeInteger(k)&&k>=0
  if(![r.n,r.m,r.done,r.generated,r.tests,r.open].every(valid)||r.n<1||r.m<1||
      !Array.isArray(r.tasks)||r.tasks.length+r.done!==r.generated||
      new Set(r.tasks.map(t=>t.index)).size!==r.tasks.length||
      r.tasks.some(t=>!valid(t.index)||t.index>=r.generated)||
      (r.total!==null&&(!valid(r.total)||r.generated>r.total))||
      (['excluded','open'].includes(r.status)&&(r.done!==r.total||r.tasks.length||
       (r.status==='excluded')!==(r.open===0))))throw Error('Повреждены счётчики или очередь '+r.id)
}
class Store {
  constructor(folder,copyTo,{history=false}={}) {
    fs.mkdirSync(folder,{recursive:true})
    this.file=path.join(folder,'runs.sqlite')
    if(copyTo && path.resolve(copyTo)!==path.resolve(this.file)) {
      this.copyTo=copyTo
      fs.mkdirSync(path.dirname(copyTo),{recursive:true})
      if(!fs.existsSync(this.file) && fs.existsSync(copyTo)){
        fs.copyFileSync(copyTo,this.file+'.restore')
        fs.renameSync(this.file+'.restore',this.file)
      }
    }
    const db=this.db=new DatabaseSync(this.file)
    db.exec('PRAGMA busy_timeout=5000; PRAGMA journal_mode=WAL; PRAGMA synchronous=FULL;'+
       'CREATE TABLE IF NOT EXISTS runs(id TEXT PRIMARY KEY,rec TEXT NOT NULL,digest TEXT NOT NULL);'+
       'CREATE TABLE IF NOT EXISTS candidates(id TEXT NOT NULL,idx INTEGER NOT NULL,edges TEXT NOT NULL,PRIMARY KEY(id,idx));'+
       'CREATE TABLE IF NOT EXISTS memo(key TEXT PRIMARY KEY,reason TEXT,origin TEXT,digest TEXT);')
    db.exec('CREATE TABLE IF NOT EXISTS roots(pattern TEXT NOT NULL,width INTEGER NOT NULL,proof TEXT NOT NULL,digest TEXT NOT NULL,PRIMARY KEY(pattern,width))')
    this.match=db.prepare('SELECT * FROM roots WHERE pattern=? ORDER BY width DESC')
    this.cacheRoot=db.prepare('INSERT OR REPLACE INTO roots VALUES(?,?,?,?)')
    const {Knowledge}=require('./transfer/knowledge.cjs')
    this.bank=new Knowledge(folder,history)
    this.rules=new Map()
    this.ruleLog=[]
    this.rootsSaved=0
    this.put=db.prepare('INSERT OR REPLACE INTO runs VALUES(?,?,?)')
    this.add=db.prepare('INSERT INTO candidates VALUES(?,?,?)')
    this.getCount=db.prepare('SELECT count(*) AS n FROM candidates WHERE id=?')
    this.memo=new Map()
    this.series=[]
    this.seed=0
    const seed=JSON.parse(fs.readFileSync(path.join(__dirname,'transfer','seed.json'),'utf8'))
    if(seed.version!==1)throw Error('Версия архива неизвестна')
    for(const [rank,R,reason] of seed.items) {
      if(!['failed','solvable'].includes(reason)||solveRelations(rank,R)!==reason)
        throw Error('Архив не прошёл проверку')
      this.learn([JSON.stringify([rank,R]),reason,'6×10'])
    }
    this.seed=this.memo.size
    if(history)this.bank.builtin(this.series)
    this.changeCount=this.bank.db.prepare('SELECT total_changes() AS n')
    this.warm()
    this.generation=0
    this.copied=0
    this.copyWarning=null
    this.wal=new (require('./wal.cjs').Checkpoints)(this)
  }
  accept(key,reason,origin){
    if(reason==='pair')this.retain(key,JSON.parse(key))
    else this.learn([key,reason,origin])
  }
  warm(){
    this.bank.warm((...row)=>this.accept(...row))
    this.warmedAt=this.changeCount.get().n
  }
  restoreMemo(rows){
    const checked=new Map()
    for(const row of rows){
      if(!this.memo.has(row.key)&&!checked.has(row.key)&&verifiedMemo(row))
        checked.set(row.key,[row.key,row.reason,row.origin])
    }
    const {fresh}=this.bank.apply('history',[...checked.values()],[],[],false)
    for(const row of fresh)this.accept(...row)
    return fresh.length
  }
  learn(row){
    if(this.memo.has(row[0]))return false
    this.memo.set(row[0],row)
    this.series.push(row)
    if(this.memo.size>maxMemo){
      // Only unique admissions enter series. compact() and jobs.pump()
      // always retain the last maxMemo rows, in the same FIFO order.
      this.memo.delete(this.series[this.series.length-maxMemo-1][0])
    }
    return true
  }
  retain(key,rule){
    this.add74?.(rule)
    if(this.rules.has(key))return
    this.rules.set(key,rule)
    this.ruleLog.push(rule)
    if(this.rules.size>maxRules)this.rules.delete(this.rules.keys().next().value)
  }
  compact(){
    if(this.bank){
      if(Atomics.load(this.bank.changes,0)!==(this.compactVersion||0)){
        this.compactVersion=Atomics.load(this.bank.changes,0)
        // New searches must not be primed with superseded implications.
        this.memo.clear();this.rules.clear();this.series=[];this.ruleLog=[]
        this.warmedAt=null
      }
      // The coordinator owns all writes. Starting the first run after
      // bootstrap should not re-prove the very same warm set twice.
      if(this.warmedAt!==this.changeCount.get().n)this.warm()
      // The best proofs are sent first to the transfer index. Keep the
      // storage order intact for FIFO accounting.
    }
    this.ruleLog=[...this.rules.values()]
    // Called only between jobs. Workers are then reset to this snapshot.
    this.series=[...this.memo.values()]
  }
  load(){
    const runs=new Map()
    for(const {id,rec,digest} of this.db.prepare('SELECT * FROM runs').iterate()){
      if(sha(rec)!==digest)throw Error('Нарушена контрольная сумма состояния '+id)
      const r=JSON.parse(rec)
      if(r.id!==id || this.getCount.get(id).n!==r.open)throw Error('Неполная запись '+id)
      // Only a named, byte-for-byte known release can reuse the previous
      // traversal. A changed engine or a different enumeration mode misses.
      if(compatible(r.version)){r.version=version;delete r.knowledgeLimit}
      check(r)
      if(r.version!==version){
        r.status='incompatible'
        r.reason='Версия алгоритма изменилась. Для этого размера начнётся новый обход.'
      }
      runs.set(id,r)
    }
    return runs
  }
  matchRoot(n,m,edges){
    // Identical numerical labels in the same orientation. The width is the
    // only free parameter. Matching only by root number would be unsafe.
    const key=JSON.stringify([n,edges])
    for(const {width,proof,digest} of this.match.all(key)){
      if(width===m||digest!==sha(JSON.stringify([key,width,proof])))continue
      const t=JSON.parse(proof)
      if(!compatible(t.version) || !(t.maxFull<m))continue
      // A proof that used root priority must have the same ordering
      // and the same eligible competing centres at either width.
      const sameOrder=n!==width && n!==m && !(n===6&&width===10) &&
        (!(n&1) || (3*n>2*width)===(3*n>2*m))
      const transferable=t.independent||sameOrder
      if(m<width && transferable || m>width && t.independent && t.wide)return n+'×'+width
    }
    return null
  }
  save(r,candidates=[],saved=[],proof,rules=[],usage=[],pending=[]){
    check(r)
    // Independent commits are safe: facts never certify cursor progress.
    // A crash between databases can only leave an extra verified lemma.
    const origin=Math.min(r.n,r.m)+'\u00d7'+Math.max(r.n,r.m)
    const {fresh,out}=this.bank.apply(origin,saved,rules,usage,true,pending,r.status==='running')
    r.reuse.saved+=out.systems
    r.reuse.rulesSaved=(r.reuse.rulesSaved||0)+out.pairs
    r.experience??={}
    for(const [k,v] of Object.entries(out))r.experience[k]=(r.experience[k]||0)+v
    const rec=JSON.stringify(r)
    this.db.exec('BEGIN IMMEDIATE')
    try{
      this.put.run(r.id,rec,sha(rec))
      for(const itemProof of Array.isArray(proof)?proof:proof?[proof]:[]){
        const {n,m,edges,maxFull,independent,wide}=itemProof
        const key=JSON.stringify([n,edges])
        const t=JSON.stringify({version,maxFull,independent,wide})
        this.cacheRoot.run(key,m,t,sha(JSON.stringify([key,m,t])))
        if(++this.rootsSaved>=4096){
          this.db.exec('DELETE FROM roots WHERE rowid IN (SELECT rowid FROM roots ORDER BY rowid DESC LIMIT -1 OFFSET 120000)')
          this.rootsSaved=0
        }
      }
      for(let j=0;j<candidates.length;j++)
        this.add.run(r.id,r.open-candidates.length+j,JSON.stringify(candidates[j]))
      this.db.exec('COMMIT')
    }catch(e){this.db.exec('ROLLBACK');throw e}
    for(const row of fresh)this.accept(...row)
    this.generation++
  }
  *candidates(id,limit){
    const query=this.db.prepare('SELECT edges FROM candidates WHERE id=? AND idx<? ORDER BY idx')
    for(const row of query.iterate(id,limit))yield JSON.parse(row.edges)
  }
  async snapshot(){
    if(!this.copyTo || this.copied===this.generation)return
    if(this.copying)return this.copying
    const gen=this.generation
    const tmp=this.file+'.snapshot'
    this.copying=(async()=>{
      try{
        await backup(this.db,tmp)
        await fs.promises.copyFile(tmp,this.copyTo+'.part')
        await fs.promises.rename(this.copyTo+'.part',this.copyTo)
        this.copied=gen
        this.copyWarning=null
      }catch(e){this.copyWarning='Резервная копия не обновлена. '+e.message;console.error(this.copyWarning)}
      finally{this.copying=null}
    })()
    return this.copying
  }
  async close(){
    await this.snapshot()
    if(this.copied!==this.generation)await this.snapshot()
    await this.wal.close()
    try{this.bank.close()}finally{this.db.close()}
  }
}
module.exports={Store,check,version,compatible,maxMemo,maxRules,verifiedRule}
