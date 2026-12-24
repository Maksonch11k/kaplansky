'use strict'
// A Windows launch from WSL stages only runtime files on NTFS. Each version
// has its own immutable directory, while the SQLite path keeps its old key.
const fs=require('node:fs')
const fsp=fs.promises
const path=require('node:path')
const {createHash,randomUUID}=require('node:crypto')
const {DatabaseSync}=require('node:sqlite')

function files(root) {
  const list=['launch.cjs','local_runtime.cjs','resources.cjs','start.cmd','find_node.cmd','server.cjs','jobs.cjs','parts.cjs','store.cjs','wal.cjs','worker.cjs','large.cjs',
              'transfer/index.cjs','transfer/inherit.cjs','start.cjs','transfer/maintenance.cjs','transfer/reduce.cjs','transfer/ram.cjs','transfer/hot.cjs','transfer/knowledge.cjs','transfer/verify.cjs','transfer/generalize.cjs','transfer/knowledge.gz','transfer/knowledge.json','transfer/archive.cjs','transfer/v4.bin','transfer/seed.json','package.json']
  // Optional hint archive. Never stage unbounded data from a damaged file.
  try{
    const hints='transfer/deletions64.bin',f=path.join(root,hints)
    if(fs.statSync(f).size===8847580){fs.accessSync(f,fs.constants.R_OK);list.push(hints)}
  }catch{}
  list.push('cycles/web.cjs','cycles/build.cjs','cycles/run.cjs')
  const solver=process.platform==='win32'?'cycles/search64.exe':'cycles/search64'
  if(fs.existsSync(path.join(root,solver)))list.push(solver)
  for(const name of fs.readdirSync(path.join(root,'engine')).sort()){
    if(name.endsWith('.cjs')&&!name.includes('test'))list.push('engine/'+name)
  }
  for(const name of fs.readdirSync(path.join(root,'static')).sort()){
    if(fs.statSync(path.join(root,'static',name)).isFile())list.push('static/'+name)
  }
  if(fs.existsSync(path.join(root,'native','addon.cpp'))){
    list.push('native/addon.cpp','native/kap_engine.hpp','native/siblings.hpp','native/collect.hpp','native/layers.hpp','native/differences.hpp','native/basis_moves.hpp','native/filters.hpp','native/aliases.hpp','native/shifts.hpp','native/recheck.hpp','native/orbits.hpp','native/prepair.hpp','native/modular.hpp','native/cubic.hpp','native/cubic_data.hpp','native/map_state.hpp','native/residual.hpp','native/coverage.hpp','native/charts.hpp','native/tail.hpp','native/packing.hpp','native/tail_cosets.hpp','native/star.hpp','native/normal.hpp','native/polynomial.hpp','native/polynomial_data.hpp','native/relation_data.hpp','native/nogoods.hpp','native/lemmas.hpp','native/walk.hpp')
    for(const name of fs.readdirSync(path.join(root,'native')).sort())
      if(name.endsWith('63.hpp')||name.endsWith('64.hpp')||name.endsWith('65.hpp')||name==='gaps65_data.hpp')list.push('native/'+name)
    list.push('native/dense67.hpp','native/cosets72.hpp','native/blocks73.hpp','native/learning67.hpp','native/apply74.hpp','native/iso66.hpp','native/bridge66.c','build.cjs')
    for(const name of fs.readdirSync(path.join(root,'native','nauty')).sort())
      list.push('native/nauty/'+name)
    const addon=process.platform==='win32'?'native/kap-win.node':'native/kap.node'
    if(fs.existsSync(path.join(root,addon)))list.push(addon)
  }
  return list
}
function stage(source,folder) {
  const digest=createHash('sha256')
  const payload=files(source).map(name=>{
    const data=fs.readFileSync(path.join(source,name))
    digest.update(JSON.stringify([name,data.length])).update(data)
    return {name,data}
  })
  const dest=path.join(folder,digest.digest('hex'))
  if(!fs.existsSync(dest)){
    fs.mkdirSync(folder,{recursive:true})
    const scratch=fs.mkdtempSync(path.join(folder,'build-'))
    for(const {name,data} of payload){
      const f=path.join(scratch,name)
      fs.mkdirSync(path.dirname(f),{recursive:true})
      fs.writeFileSync(f,data,{flag:'wx',mode:name==='cycles/search64'?0o755:0o644})
    }
    try{fs.renameSync(scratch,dest)}catch(e){if(!fs.existsSync(dest))throw e}
  }
  for(const {name,data} of payload){
    if(!fs.readFileSync(path.join(dest,name)).equals(data))throw Error('Local runtime differs: '+name)
  }
  return dest
}
function checkSnapshot(file) {
  if(process.platform==='win32'&&file.startsWith('\\\\')){
    const target=path.join(require('node:os').tmpdir(),'kap-snapshot-'+randomUUID()+'.sqlite')
    fs.copyFileSync(file,target,fs.constants.COPYFILE_EXCL)
    try{return checkSnapshot(target)}
    finally{fs.unlinkSync(target)}
  }
  const db=new DatabaseSync(file,{readOnly:true})
  try{
    if(db.prepare('PRAGMA quick_check').get().quick_check!=='ok')throw Error('Invalid SQLite snapshot')
    let runs=0
    for(const {rec,digest} of db.prepare('SELECT rec,digest FROM runs').iterate()){
      if(createHash('sha256').update(rec).digest('hex')!==digest)throw Error('Invalid run checksum')
      JSON.parse(rec)
      runs++
    }
    return runs
  }finally{db.close()}
}
function owner(folder) {
  fs.mkdirSync(folder,{recursive:true})
  const lock=new DatabaseSync(path.join(folder,'supervisor.lock.sqlite'))
  try{lock.exec('PRAGMA busy_timeout=0; BEGIN EXCLUSIVE')}
  catch(e){lock.close();throw Error('Another launcher owns this queue. '+e.message)}
  return lock
}
function prepareBackup(folder,local,remote) {
  fs.mkdirSync(path.dirname(local),{recursive:true})
  if(fs.existsSync(path.join(folder,'runs.sqlite')))return
  // Only restore before the very first start on this machine or after
  // a lost local database. A present live database always wins.
  if(fs.existsSync(local)){checkSnapshot(local);return}
  if(!fs.existsSync(remote))return
  const tmp=local+'.'+randomUUID()+'.part'
  fs.copyFileSync(remote,tmp,fs.constants.COPYFILE_EXCL)
  checkSnapshot(tmp)
  fs.renameSync(tmp,local)
}
function mirror(local,remote) {
  let last='',busy=null,warn=''
  async function copy(){
    try{
      const meta=await fsp.stat(local,{bigint:true})
      const tag=meta.ino+':'+meta.mtimeNs+':'+meta.size
      if(last===tag)return true
      await fsp.mkdir(path.dirname(remote),{recursive:true})
      const tmp=remote+'.windows.part'
      await fsp.copyFile(local,tmp)
      await fsp.rename(tmp,remote)
      last=tag
      if(warn)console.log('WSL backup available again')
      warn=''
      return true
    }catch(e){
      if(e.code==='ENOENT'&&e.path===local)return false
      if(warn!==e.code)console.warn('WSL backup pending. Local checkpoint retained.',e.message)
      warn=e.code
      return false
    }
  }
  return ()=>busy??(busy=copy().finally(()=>{busy=null}))
}
module.exports={stage,owner,checkSnapshot,prepareBackup,mirror}
