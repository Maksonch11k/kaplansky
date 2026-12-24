'use strict'
const fs=require('node:fs'),path=require('node:path')
const {createHash}=require('node:crypto')
function attach(native){
  if(!native?.archive||process.env.KAP_DISABLE_ARCHIVE==='1')return 0
  let size=native.archive(new Int32Array(0))
  if(size)return size
  const raw=fs.readFileSync(path.join(__dirname,'v4.bin'))
  const sha=createHash('sha256').update(raw).digest('hex')
  if(sha!=='4175085538771b68542240f426babb86e78d754ace5a9c3202113fdb02f40a2f')throw Error('Damaged v4 hints')
  size=native.archive(new Int32Array(raw.buffer,raw.byteOffset,raw.length/4))
  if(size!==383271)throw Error('Archive index failed')
  return size
}
module.exports={attach}
