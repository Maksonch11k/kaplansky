'use strict'
// Append facts from legacy last.sqlite backups. Never touch the queue.
const path=require('node:path'),fs=require('node:fs'),os=require('node:os')
const {gunzipSync}=require('node:zlib')
const {owner}=require('./local_runtime.cjs')
const {harvest}=require('./transfer/harvest.cjs')
const {Knowledge}=require('./transfer/knowledge.cjs')
function merge(sources,folder=path.join(__dirname,'state')){
  if(!sources.length)throw Error('Use node learn.cjs path/to/last.sqlite')
  if(process.platform==='win32'&&folder.startsWith('\\\\'))throw Error('Use a local Windows folder for SQLite')
  const lock=owner(folder)
  const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-learning-input-'))
  let bank
  try{
    const pack=path.join(tmp,'checked.gz')
    harvest(pack,sources)
    bank=new Knowledge(folder,true)
    const before=bank.info()
    const rows=gunzipSync(fs.readFileSync(pack)).toString().split('\n').filter(Boolean)
    for(let i=0;i<rows.length;i+=256){
      const systems=[],pairs=[]
      for(const row of rows.slice(i,i+256)){
        const [key,reason,origin]=JSON.parse(row)
        if(reason==='pair')pairs.push(JSON.parse(key))
        else systems.push([key,reason,origin])
      }
      bank.apply('history',systems,pairs)
    }
    const after=bank.info()
    console.log('Added systems',after.systems-before.systems,'added pairs',after.pairs-before.pairs,
      'including new generalizations',after.general-before.general)
    return after
  }finally{
    bank?.close();lock.close()
    for(const f of fs.readdirSync(tmp))fs.unlinkSync(path.join(tmp,f))
    fs.rmdirSync(tmp)
  }
}
module.exports={merge}
if(require.main===module){
  try{merge(process.argv.slice(2))}
  catch(e){console.error(e.message);process.exitCode=1}
}
