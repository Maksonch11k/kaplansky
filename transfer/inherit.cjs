'use strict'
// A consistent snapshot of knowledge only. A read transaction pins a
// single WAL snapshot, even if a legacy worker commits during backup.
const {DatabaseSync,backup}=require('node:sqlite')
const {randomUUID}=require('node:crypto')
const path=require('node:path'),fs=require('node:fs')
async function inherit(source,target){
  const dest=path.join(target,'knowledge.sqlite')
  if(fs.existsSync(dest))return false
  if(!fs.existsSync(source))throw Error('Missing knowledge database: '+source)
  const tmp=dest+'.'+randomUUID()+'.snapshot'
  const db=new DatabaseSync(source,{readOnly:true})
  try{
    db.exec('PRAGMA busy_timeout=3500;PRAGMA query_only=ON;PRAGMA cache_size=-4096;BEGIN')
    const names=new Set(db.prepare("SELECT name FROM sqlite_master WHERE type='table'").all().map(r=>r.name))
    if(!['facts','imports','totals'].every(t=>names.has(t))||names.has('runs')||names.has('candidates'))
      throw Error('Expected Turbo 6 knowledge.sqlite')
    db.prepare('SELECT id,key,kind,reason,origin,digest,tag,scope,us,parents,anchor,hits,cells,score FROM facts LIMIT 1').get()
    console.log('Копирую знания из '+source)
    await backup(db,tmp,{rate:1024})
    db.exec('ROLLBACK')
    const check=new DatabaseSync(tmp)
    try{
      check.exec('PRAGMA cache_size=-4096')
      // Rebuild only the private, unpublished snapshot. Keep IDs and
      // their gaps so an interrupted reduction can replay the same FIFO.
      if(check.prepare('PRAGMA main.index_list(reduce_pending)').all().some(i=>i.origin==='u')){
        check.exec('BEGIN IMMEDIATE')
        try{
          check.exec(`ALTER TABLE reduce_pending RENAME TO reduce_prior;
            CREATE TABLE reduce_pending(id INTEGER PRIMARY KEY,key TEXT NOT NULL,origin TEXT NOT NULL);
            INSERT INTO reduce_pending SELECT id,key,origin FROM reduce_prior ORDER BY id;`)
          const counts=check.prepare('SELECT (SELECT count(*) FROM reduce_prior) AS prior,(SELECT count(*) FROM reduce_pending) AS current').get()
          if(counts.prior!==counts.current)throw Error('Incomplete pending queue')
          check.exec('DROP TABLE reduce_prior; COMMIT')
        }catch(e){check.exec('ROLLBACK');throw e}
      }
      check.exec('PRAGMA wal_checkpoint(TRUNCATE)')
      if(check.prepare('PRAGMA quick_check').get().quick_check!=='ok')throw Error('Invalid knowledge snapshot')
    }finally{check.close()}
    if(fs.existsSync(dest))throw Error('Target already exists')
    fs.renameSync(tmp,dest)
    return true
  }finally{
    db.close()
    for(const suffix of ['','-shm','-wal'])if(fs.existsSync(tmp+suffix))fs.unlinkSync(tmp+suffix)
  }
}
// Copy both databases while the previous launcher is closed. Publish
// them together, by renaming a new directory on the same filesystem.
async function upgrade(source,target){
  if(fs.existsSync(target))return false
  const name=path.basename(path.dirname(source))
  const label=['Turbo63','Turbo62'].includes(name)?name:'Turbo61'
  const old=path.join(source,'runs.sqlite'),knowledge=path.join(source,'knowledge.sqlite')
  if(!fs.existsSync(old)||!fs.existsSync(knowledge))throw Error('Для переноса из ' + label + ' нужны runs.sqlite и knowledge.sqlite.')
  const local=require('../local_runtime.cjs')
  const {check,version,compatible}=require('../store.cjs')
  let lock,stage
  try{
    try{lock=local.owner(source)}
    catch(e){throw Error('Поставьте перебор ' + label + ' на паузу и закройте его сервер перед переносом. '+e.message)}
    stage=fs.mkdtempSync(target+'.upgrade-')
    const file=path.join(stage,'runs.sqlite')
    const db=new DatabaseSync(old,{readOnly:true})
    try{await backup(db,file)}finally{db.close()}
    local.checkSnapshot(file)
    const copy=new DatabaseSync(file)
    try{
      const count=copy.prepare('SELECT count(*) AS n FROM candidates WHERE id=?')
      for(const row of copy.prepare('SELECT id,rec FROM runs').iterate()){
        const r=JSON.parse(row.rec)
        if(!compatible(r.version))throw Error('Несовместимая очередь в ' + label + '. Проверьте режим KAP_ENUMERATE.')
        r.version=version;check(r)
        if(r.id!==row.id||count.get(row.id).n!==r.open)throw Error('Неполная очередь в ' + label + '.')
        if(['running','preparing','pausing','stopping'].includes(r.status))
          throw Error('Сначала поставьте расчёт на паузу в ' + label + ' и закройте сервер.')
      }
      copy.exec('PRAGMA wal_checkpoint(TRUNCATE)')
    }finally{copy.close()}
    await inherit(knowledge,stage)
    if(fs.existsSync(target))throw Error('Целевая папка уже существует.')
    fs.renameSync(stage,target)
    stage=null
    console.log('Очередь и знания из ' + label + ' скопированы. Исходные данные сохранены.')
    return true
  }finally{
    lock?.close()
    if(stage){
      for(const f of fs.readdirSync(stage))fs.unlinkSync(path.join(stage,f))
      fs.rmdirSync(stage)
    }
  }
}
module.exports={inherit,upgrade}
