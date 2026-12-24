'use strict'
// MiB. Never include swap in an admission decision. No timer or background
// process: check between worker messages, before dispatching more work.
const os=require('node:os')
const fs=require('node:fs')
const path=require('node:path')
const MiB=2**20
const windows=process.platform==='win32'
const wsl=process.platform==='linux'&&/microsoft/i.test(os.release())
function available(){
  if(!wsl)return windows?Math.floor(os.freemem()/MiB):Infinity
  const read=f=>fs.readFileSync(f,'utf8').trim()
  try{
    let value=Math.floor(Number(/^MemAvailable:\s+(\d+)/m.exec(read('/proc/meminfo'))[1])/1024)
    const group=read('/proc/self/cgroup').split('\n').find(x=>x.startsWith('0::'))?.slice(3)
    const root='/sys/fs/cgroup'
    let dir=group&&!group.split('/').includes('..')?path.join(root,group):root
    for(;;){
      const f=path.join(dir,'memory.max')
      if(fs.existsSync(f)){
        const max=read(f)
        if(max!=='max')value=Math.min(value,Math.floor((Number(max)-Number(read(path.join(dir,'memory.current'))))/MiB))
      }
      if(dir===root||!dir.startsWith(root+'/'))break
      dir=path.dirname(dir)
    }
    return Number.isFinite(value)?Math.max(0,value):0
  }catch{return 0}
}
// The reserve is for the rest of the system, not a process memory cap.
// At low memory let a worker finish and retire before pausing the queue.
function reserve(guest){return guest?640:384}
function floor(guest){return guest?384:256}
function capacity(requested,mib,guest=wsl,override){
  const keep=Number.isSafeInteger(override)&&override>=floor(guest)?override:reserve(guest)
  // 96 MiB for planning and 224 MiB per worker, including native caches.
  return Math.max(0,Math.min(requested,Math.floor((mib-keep-96)/224)))
}
function admit(requested){return capacity(requested,available(),wsl,Number(process.env.KAP_RESERVE_MIB))}
function pressure(mib=available(),guest=wsl){
  if(mib<floor(guest))return 'pause'
  return mib<reserve(guest)?'reduce':'ok'
}
function critical(){return pressure()==='pause'}
module.exports={admit,pressure,critical,available,capacity}
