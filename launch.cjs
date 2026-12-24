'use strict'
// A local supervisor. It lives only while launched and never installs a service.
const {spawn}=require('node:child_process')
const path=require('node:path')
const os=require('node:os')
const fs=require('node:fs')
const {createHash}=require('node:crypto')
const args=process.argv.slice(2)
const treeOnly=process.env.KAP_TREE7==='1'
const localState=path.join(__dirname,'state',treeOnly?'tree7':'')
const [major,minor]=process.versions.node.split('.').map(Number)
if(major<22||major===22&&minor<13)throw Error('Use Node.js 24 or >=22.13')
let runtime=__dirname,lock,mirror,interval
const idx=args.indexOf('--min-workers')
const number=idx===-1?process.env.KAP_MIN_WORKERS??'0':args[idx+1]
if(!/^\d+$/.test(number)||Number(number)>os.availableParallelism())throw Error('Invalid --min-workers. Allowed: 0..'+os.availableParallelism())
const at=args.indexOf('--knowledge-from')
if(at>=0&&(!args[at+1]||args[at+1].startsWith('--')))throw Error('Missing path for --knowledge-from')
const source=at>=0?path.resolve(args.splice(at,2)[1]):null
const rescue=args.includes('--local-rescue')
if(rescue)args.splice(args.indexOf('--local-rescue'),1)
if(process.platform==='win32' && (rescue||__dirname.startsWith('\\\\'))){
  const local=require('./local_runtime.cjs')
  const key=rescue?path.basename(path.dirname(__dirname)):createHash('sha256').update(__dirname.toLowerCase()).digest('hex').slice(0,12)
  const home=path.join(os.homedir(),'AppData','Local','Temp','kap6-plan',treeOnly?'general-turbo-v72-tree':'general-turbo-v72')
  // Resolve user-specified relative paths before changing the child's working directory.
  for(const name of ['--state','--backup']){
    const i=args.indexOf(name)
    if(i!==-1){
      if(!args[i+1]||args[i+1].startsWith('--'))throw Error('Missing path for '+name)
      args[i+1]=path.resolve(args[i+1])
    }
  }
  if(rescue){
    if(!/^[a-f0-9]{12}$/.test(key)||path.dirname(__dirname)!==path.join(home,'runtime',key))throw Error('Use the staged rescue launcher')
  }else runtime=local.stage(__dirname,path.join(home,'runtime',key))
  const custom=args.includes('--state')
  const folder=custom?args[args.indexOf('--state')+1]:path.join(home,'state','live-'+key)
  lock=local.owner(folder)
  if(!custom){
    args.push('--state',folder)
    if(!args.includes('--backup')){
      const remote=path.join(localState,'last.sqlite')
      const backup=path.join(home,'checkpoints',key,'last.sqlite')
      if(rescue){
        if(!fs.existsSync(path.join(folder,'runs.sqlite')))local.checkSnapshot(backup)
      }else{
        local.prepareBackup(folder,backup,remote)
        mirror=local.mirror(backup,remote)
      }
      args.push('--backup',backup)
    }
  }
  console.log('Windows local runtime: '+runtime)
  console.log('SQLite: '+folder)
}
if(!lock){
  const local=require('./local_runtime.cjs')
  const s=args.indexOf('--state'),t=args.indexOf('--backup')
  if(s!==-1&&(!args[s+1]||args[s+1].startsWith('--')))throw Error('Missing --state path')
  if(t!==-1&&(!args[t+1]||args[t+1].startsWith('--')))throw Error('Missing --backup path')
  const folder=s===-1?localState:path.resolve(args[s+1])
  lock=local.owner(folder)
  const backup=t===-1?path.join(folder,'last.sqlite'):path.resolve(args[t+1])
  if(t===-1)args.push('--backup',backup)
  if(!fs.existsSync(path.join(folder,'runs.sqlite'))&&fs.existsSync(backup))local.checkSnapshot(backup)
}
let child,stopping=false,failures=0,timer,closed=false
async function finish(sync){
  if(closed)return
  closed=true
  clearInterval(interval)
  clearTimeout(timer)
  try{
    if(sync&&mirror){await mirror();await mirror()}
  }finally{lock?.close()}
}
function begin(){
  if(stopping)return
  const start=Date.now()
  const file=path.join(runtime,'server.cjs')
  child=spawn(process.execPath,[file,...args],{stdio:'inherit',windowsHide:true,cwd:runtime===__dirname?process.cwd():runtime})
  child.once('error',e=>{console.error(e);process.exitCode=1;stopping=true;finish(false)})
  child.once('exit',(code,signal)=>{
    child=null
    if(stopping||code===0||code===98||signal==='SIGINT'){
      if(code===98)process.exitCode=98
      finish(code!==98)
      return
    }
    if(Date.now()-start>60000)failures=0
    if(++failures>5){console.error('Repeated failure. See the server log.');process.exitCode=1;finish(false);return}
    const wait=Math.min(30000,1500*2**(failures-1))
    console.error(new Date().toISOString()+' Server stopped ('+(signal||code)+'). Restarting from SQLite in '+wait+' ms.')
    timer=setTimeout(begin,wait)
  })
}
for(const sig of ['SIGINT','SIGTERM','SIGBREAK'])process.on(sig,()=>{
  stopping=true
  if(child)child.kill('SIGTERM')
  else finish(true)
})
async function startup(){
  if(source){
    const i=args.indexOf('--state')
    const folder=i===-1?path.join(__dirname,'state'):path.resolve(args[i+1])
    await require('./transfer/inherit.cjs').inherit(source,folder)
  }
  if(!stopping)begin()
}
startup().catch(e=>{console.error(e.message);process.exitCode=1;finish(false)})
if(mirror){
  interval=setInterval(()=>{if(child)mirror()},15000)
  interval.unref()
}
