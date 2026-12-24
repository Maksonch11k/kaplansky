'use strict'
const fs=require('node:fs'),path=require('node:path')
const {execFileSync}=require('node:child_process')
const os=require('node:os')
const root=__dirname, win=process.platform==='win32'
const output=win?'search64.exe':'search64'
const executable=path.join(root,output)
const native=path.join(root,'..','native')
function build(){
  const temp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-cycles-'))
  const files=[
    ...['cycles.cpp','queue.hpp','parallel.hpp','cycle5_id.hpp'].map(f=>[root,f]),
    ...fs.readdirSync(native).filter(f=>f.endsWith('.hpp')).map(f=>[native,f])
  ]
  const staging=executable+'.build-'+process.pid
  try{
    for(const [d,f] of files)fs.copyFileSync(path.join(d,f),path.join(temp,f),fs.constants.COPYFILE_EXCL)
    const args=['-O3','-DNDEBUG','-std=c++17','-pthread']
    if(win)args.push('-static','-Wl,--stack,16777216')
    args.push('cycles.cpp','-o',output)
    execFileSync(process.env.CXX||'g++',args,{cwd:temp,stdio:'inherit',windowsHide:true})
    const dest=path.join(temp,output)
    const records=[['--full','3','14','0'],['--parallel','3','14','2']].map(args=>
        JSON.parse(execFileSync(dest,args,{cwd:temp,encoding:'utf8',windowsHide:true,stdio:['ignore','pipe','pipe']})))
    if(records.some(r=>r.status!=='excluded'||r.templates!==3||r.closed!==3||r.open||r.paused||r.checks!==records[0].checks))throw Error('Unexpected cycle proof')
    fs.copyFileSync(dest,staging,fs.constants.COPYFILE_EXCL)
    fs.renameSync(staging,executable)
    return executable
  }finally{
    for(const [,f] of files)fs.rmSync(path.join(temp,f),{force:true})
    fs.rmSync(path.join(temp,output),{force:true})
    if(!fs.readdirSync(temp).length)fs.rmdirSync(temp)
  }
}
if(require.main===module)console.log(build())
module.exports={build,executable}
