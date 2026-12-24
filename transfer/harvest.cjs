'use strict'
// Read only independent copies. Never load a run, cursor, candidate or root.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {gzipSync}=require('node:zlib')
const {DatabaseSync}=require('node:sqlite')
const {sha,digest:sign,system,prove,rule}=require('./verify.cjs')
const {native}=require('../engine/backend.cjs')
const assert=require('node:assert/strict')
function harvest(dest,sources){
  assert(native?.rule&&sources.length>0)
  const keys=new Set(require('./seed.json').items.map(([rank,R])=>JSON.stringify([rank,R])))
  const result=[],log=[]
  for(const name of sources){
    const dir=fs.mkdtempSync(path.join(os.tmpdir(),'kap6-proof-'))
    const copy=path.join(dir,'source.sqlite')
    const info={n:0,added:0,duplicate:0,unproved:0}
    try{
      fs.copyFileSync(name,copy,fs.constants.COPYFILE_EXCL)
      const db=new DatabaseSync(copy,{readOnly:true})
      try{
        assert.equal(db.prepare('PRAGMA quick_check').get().quick_check,'ok')
        const tables=new Set(db.prepare("SELECT name FROM sqlite_master WHERE type='table'").all().map(t=>t.name))
        if(tables.has('memo'))for(const row of db.prepare('SELECT key,reason,origin,digest FROM memo').iterate()){
          ++info.n
          const {key,reason,origin,digest}=row
          if(keys.has(key)){++info.duplicate;continue}
          const t=system(key)
          const local=t&&sign(key,reason,origin)===digest&&['solvable','failed'].includes(reason)&&prove(...t)
          if(!local){++info.unproved;continue}
          const label=/^\d{1,3}[x\u00d7]\d{1,3}$/.test(origin)?origin:'history'
          keys.add(key);result.push([key,local,label]);++info.added
        }
        if(tables.has('nogoods'))for(const {premises,digest} of db.prepare('SELECT premises,digest FROM nogoods').iterate()){
          ++info.n
          if(keys.has(premises)){++info.duplicate;continue}
          if(sha(premises)!==digest||!rule(JSON.parse(premises))){++info.unproved;continue}
          keys.add(premises);result.push([premises,'pair','history']);++info.added
        }
      }finally{db.close()}
    }finally{
      for(const item of fs.readdirSync(dir))fs.unlinkSync(path.join(dir,item))
      fs.rmdirSync(dir)
    }
    log.push(info);console.log(log.length,info)
  }
  const bytes=gzipSync(result.map(x=>JSON.stringify(x)).join('\n'),{level:6})
  fs.writeFileSync(dest,bytes,{flag:'wx'})
  console.log(result.length,bytes.length,sha(bytes))
}
if(require.main===module)harvest(process.argv[2],process.argv.slice(3))
module.exports={harvest}
