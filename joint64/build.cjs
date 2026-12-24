'use strict'
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {execFileSync,spawnSync}=require('node:child_process')
const win=process.platform==='win32', output=win?'search64.exe':'search64'
const executable=path.join(__dirname,output)
function build(){
  const src=path.join(__dirname,'src'), native=path.join(__dirname,'..','native')
  const files=[
    ...['proof.cpp','batch.hpp','adjust.hpp'].map(f=>[src,f]),
    ...fs.readdirSync(native).filter(f=>f.endsWith('.hpp')).map(f=>[native,f])
  ]
  const temp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-joint-'))
  const dest=path.join(temp,output),staging=executable+'.build-'+process.pid
  let staged=false
  try{
    for(const [d,f] of files)fs.copyFileSync(path.join(d,f),path.join(temp,f),fs.constants.COPYFILE_EXCL)
    const args=['-std=c++17','-O3']
    if(win)args.push('-static','-Wl,--stack,16777216')
    args.push('proof.cpp','-o',output)
    execFileSync(process.env.CXX||'g++',args,{cwd:temp,stdio:'inherit',windowsHide:true})
    // Never install a binary that reports success on an exhausted budget.
    const input='7 10 9589 7 0 1 0 1 0 1 1 2 0 2 2 0 0 2 3 2 0 2 4 3 0 3 5 3 0 1 6 5\n'
    const z=spawnSync(dest,['1'],{cwd:temp,input,encoding:'utf8',windowsHide:true})
    if(z.error)throw z.error
    const r=JSON.parse(z.stdout)
    if(z.status!==1||r.excluded!==false||r.reason!=='budget'||r.i!==9589||
       JSON.stringify(r.edges)!==JSON.stringify(input.trim().split(' ').slice(4).map(Number)))
      throw Error('Unexpected joint search result')
    fs.copyFileSync(dest,staging,fs.constants.COPYFILE_EXCL)
    staged=true
    fs.renameSync(staging,executable)
    staged=false
    return executable
  }finally{
    if(staged)fs.rmSync(staging,{force:true})
    for(const [,f] of files)fs.rmSync(path.join(temp,f),{force:true})
    fs.rmSync(dest,{force:true})
    if(!fs.readdirSync(temp).length)fs.rmdirSync(temp)
  }
}
if(require.main===module)console.log(build())
module.exports={build,executable}
