'use strict'
const {parentPort:p,workerData:d}=require('node:worker_threads')
const post=p.postMessage.bind(p)
let t,c
p.on('message',()=>{t=performance.now();c=process.threadCpuUsage()})
p.postMessage=msg=>{
 const {user,system}=process.threadCpuUsage(c)
 let projections
 if(native.project65){
  const values=new Int32Array(6)
  projections={budget:native.project65(values),values:Array.from(values)}
 }
 let mining
 if(native.mining65){
  const values=new Int32Array(32)
  mining={mode:native.mining65(values),values:Array.from(values)}
 }
 post({...msg,mining,projections,work:performance.now()-t,cpu:(user+system)/1000})
}
require(d.root+'/worker.cjs')
const {native}=require(d.root+'/engine/backend.cjs')
post({ready:true,archive:native.archive(new Int32Array())})
