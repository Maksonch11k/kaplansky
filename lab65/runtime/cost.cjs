'use strict'
// Optional diagnostic interceptors, coordinator only. Inclusive times overlap.
module.exports=function instrument(root){
 const timers={}
 function wrap(obj,name,label){
  const fn=obj[name]
  if(typeof fn!=='function')throw Error('Missing '+name)
  Object.defineProperty(obj,name,{configurable:true,value:function(...args){
   const t=performance.now()
   try{return fn.apply(this,args)}
   finally{
    const item=timers[label]??={calls:0,wall:0}
    item.calls++;item.wall+=performance.now()-t
   }
  }})
 }
 const verify=require(root+'/transfer/verify.cjs')
 for(const k of ['prove','rule'])wrap(verify,k,k)
 return b=>{
  wrap(b,'apply','apply')
  wrap(b,'write','insert')
  wrap(b.miner,'add','generalize')
  wrap(b.ram,'push','ram')
  wrap(b.db,'exec','transaction')
  return ()=>{const out={...timers};for(const k in timers)delete timers[k];return out}
 }
}
