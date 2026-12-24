'use strict'
const workerUrl=URL.createObjectURL(new Blob([WORKER_SOURCE],{type:'text/javascript'}))
class LocalWorker{
  constructor(name,{workerData}) {
    this.w=new Worker(workerUrl,{name:'Kaplansky '+workerData.role})
    this.w.postMessage(workerData)
  }
  listen(type,f,once){
    if(type==='exit')return this
    const event=type==='message'?e=>f(e.data):e=>f(e.error||Error(e.message||'Ошибка вычислительного потока'))
    this.w.addEventListener(type,event,{once})
    return this
  }
  once(type,f){return this.listen(type,f,true)}
  on(type,f){return this.listen(type,f,false)}
  terminate(){this.w.terminate()}
  postMessage(x){this.w.postMessage(x)}
}
builtins['node:worker_threads']={Worker:LocalWorker}
builtins['node:os']={availableParallelism:()=>navigator.hardwareConcurrency||4}
builtins['node:path']={join:(base,f)=>base+f}
const {Store,version}=use('store.cjs')
const {Jobs,webEstimate,swap}=use('jobs.cjs')
const db=new Store()
let jobs
const ready=(async()=>{
  await db.init()
  jobs=new Jobs(db)
  const dl=document.getElementById('download')
  dl.addEventListener('click',event=>{
    event.preventDefault()
    const id=dl.dataset.run
    const r=jobs.runs.get(id)
    if(!r)return
    const run=jobs.view(r,true)
    const candidates=Array.from(db.candidates(id,run.open),E=>swap(E,run.transposed))
    if(candidates.length!==run.open)throw Error('Неполная выгрузка')
    const result={version:r.version,run,format:'[column1,column2,row1,row2], zero-based',candidates}
    const link=document.createElement('a')
    link.href=URL.createObjectURL(new Blob([JSON.stringify(result)],{type:'application/json'}))
    link.download=dl.download
    link.click()
    setTimeout(()=>URL.revokeObjectURL(link.href),15000)
  })
})()
globalThis.kaplanskyRequest=async(route,body)=>{
  await ready
  const [name,query]=route.split('?')
  const q=new URLSearchParams(query)
  if(name==='/api/estimate')return webEstimate(Number(q.get('n')),Number(q.get('m')))
  function state(id){
    const s=jobs.state(id)
    return structuredClone({...s,engine:version.slice(0,12),seed:db.seed,size:db.memo.size})
  }
  if(name==='/api/state')return state(q.get('id'))
  const result=name==='/api/start'?jobs.start(body):jobs.command(name.slice(5),body)
  return {...state(result.id),reused:result.reused}
}
addEventListener('pagehide',()=>{db.snapshot()})
addEventListener('beforeunload',event=>{
  if((db.copyWarning && jobs?.runs.size) || db.copied!==db.generation){
    event.preventDefault()
    event.returnValue=''
  }
})
