'use strict'
const {reject,certificate}=require('./group.cjs')
let native
if(typeof process!=='undefined'&&process.versions?.node&&process.env.KAP_JS!=='1'){
  try{
    const addon=process.platform==='win32'?require('../native/kap-win.node'):require('../native/kap.node')
    if(addon.blocks73&&addon.cosets72===1&&addon.lazy72===1&&addon.prefix72&&addon.hierarchy7===1&&addon.dense67&&addon.walk66&&addon.iso66&&addon.walk&&addon.probe&&addon.remember&&addon.certificate)native=addon
  }catch(e){
    if(process.env.KAP_REQUIRE_NATIVE==='1')throw e
  }
  if(!native&&process.env.KAP_REQUIRE_NATIVE==='1')throw Error('Native backend required')
}
function decode(out) {
  const R=[]
  let pos=2
  for(let i=0;i<out[1];i++){
    const len=out[pos++],w=new Array(len)
    for(let j=0;j<len;j++)w[j]=out[pos++]
    R.push(w)
  }
  return R
}
function groupTest(n,F,buf,stats,hooks){
  if(!native||hooks.js)return active=>reject(n,active,F,stats,hooks)
  const storage=new Int32Array(4096)
  return function test(active,packed){
    const out=packed||storage
    let r=packed?3:native.probe(n,active,buf,F.length,out)
    if(r===-1)return reject(n,active,F,stats,hooks)
    if(r===3){
      const rank=out[0]
      let R,hit
      if(hooks.lookup){
        R=decode(out)
        hit=hooks.lookup(rank,R)
      }
      if(hit==='unknown'||hit==='failed'||hit==='solvable'){
        stats.memoHits++
        r=hit==='unknown'?0:hit==='failed'?4:2
      }else{
        r=native.certificate(out)
        if(r===-1) {
          const reason=certificate(rank,R??=decode(out))
          r=reason==='failed'?4:reason==='solvable'?2:0
        }
        if(!r&&hooks.onUnknown){
          hooks.onUnknown(rank,R??decode(out));stats.memoStores++
        }else if(r&&hooks.record){
          hooks.record(rank,R??decode(out),r===4?'failed':'solvable');stats.memoStores++
        }
      }
      native.remember(out,r)
    }else if(out[0]>=2)stats.memoHits++
    if(r===0)return false
    if(r===1)stats.collision++
    else if(r===2)stats.solvable++
    else if(r===4)stats.failed++
    else throw Error('Invalid group test')
    return true
  }
}
module.exports={groupTest,native,decode}
