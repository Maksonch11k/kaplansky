'use strict'
const {test}=require('node:test')
const assert=require('node:assert/strict')
const {execFile}=require('node:child_process')
const path=require('node:path')
const fs=require('node:fs')
const os=require('node:os')
const {promisify}=require('node:util')
const {stage,owner}=require('../local_runtime.cjs')
test('launcher restarts its own failed server and releases the queue lock',{timeout:30000},async t=>{
  const dir=fs.mkdtempSync(path.join(os.tmpdir(),'kap-launch-'))
  t.after(()=>fs.rmSync(dir,{recursive:true,force:true}))
  const folder=path.join(dir,'state')
  const local=stage(path.join(__dirname,'..'),path.join(dir,'copy'))
  // Replace only the isolated child. The real server and SQLite recovery
  // are exercised in resilience.test.cjs.
  fs.writeFileSync(path.join(local,'server.cjs'),[
    "const fs=require('node:fs'),path=require('node:path')",
    "const file=path.join(process.argv[process.argv.indexOf('--state')+1],'count')",
    "fs.appendFileSync(file,'1')",
    "process.exit(fs.readFileSync(file,'utf8').length===1?9:0)"
  ].join('\n'))
  const {stderr}=await promisify(execFile)(process.execPath,[path.join(local,'launch.cjs'),'--state',folder,'--port','0'],{cwd:local,windowsHide:true,timeout:25000})
  assert.match(stderr,/Restarting from SQLite/)
  assert.equal(fs.readFileSync(path.join(folder,'count'),'utf8'),'11')
  owner(folder).close()
})
