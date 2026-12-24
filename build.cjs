'use strict'
// Run with the server stopped. No npm dependencies or preinstalled Node headers.
const fs=require('node:fs'),os=require('node:os'),path=require('node:path')
const {execFileSync}=require('node:child_process')
const win=process.platform==='win32'
const work=fs.mkdtempSync(path.join(os.tmpdir(),'kap-build-'))
const targets=['native']
if(process.argv.includes('--bench'))targets.push('tests/pilot/native','tests/v2/native')
for(const dir of targets){
  const src=path.join(__dirname,dir)
  for(const f of ['addon.cpp',...fs.readdirSync(src).filter(f=>f.endsWith('.hpp'))])fs.copyFileSync(path.join(src,f),path.join(work,f))
  const objects=[]
  if(dir==='native'){
    const vendor=path.join(src,'nauty')
    for(const f of fs.readdirSync(vendor))if(/\.[ch]$/.test(f))
      fs.copyFileSync(path.join(vendor,f),path.join(work,f))
    fs.copyFileSync(path.join(src,'bridge66.c'),path.join(work,'bridge66.c'))
    const units=['bridge66','nauty','nautil','nausparse','naugraph','schreier','naurng']
    const cc=['-std=gnu11','-O3','-DNDEBUG','-DUSE_TLS','-DWORDSIZE=64','-c']
    if(!win)cc.push('-fPIC')
    execFileSync(process.env.CC||'gcc',[...cc,...units.map(f=>f+'.c')],{cwd:work,stdio:'inherit',windowsHide:true})
    objects.push(...units.map(f=>f+'.o'))
  }
  const output=path.join(work,'kap.node')
  const args=['-O3','-DNDEBUG','-std=c++17','-shared',win?'-static':'-fPIC','-o','kap.node','addon.cpp',...objects]
  if(process.platform==='darwin')args.push('-undefined','dynamic_lookup')
  execFileSync(process.env.CXX||'g++',args,{cwd:work,stdio:'inherit',windowsHide:true})
  execFileSync(process.execPath,['-e',"const x=require('./kap.node');if(!x.probe||!x.certificate)process.exit(1)"],{cwd:work,stdio:'inherit',windowsHide:true})
  const dest=path.join(src,win&&dir==='native'?'kap-win.node':'kap.node')
  const part=dest+'.build-'+process.pid
  fs.copyFileSync(output,part,fs.constants.COPYFILE_EXCL)
  fs.renameSync(part,dest)
  console.log(dest)
}
for(const f of fs.readdirSync(work))fs.unlinkSync(path.join(work,f))
fs.rmdirSync(work)
