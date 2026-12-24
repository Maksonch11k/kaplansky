'use strict'
const {parentPort,workerData}=require('node:worker_threads')
const {inventory,enumerateRange,slice}=require('./engine/turbo.cjs')

function plan() {
  let seq, last
  parentPort.on('message',({n,m,first,count,after})=>{
    if(count===0) {
      const t=require('./engine/plan.cjs').counts(n,m)
      if(n<=12){
        const ref=inventory(n,m)
        if(ref.ordered!==t.ordered||ref.chosen!==t.chosen)throw Error('Не совпали два способа подсчёта стартов')
      }
      const total=Number.isSafeInteger(Number(t.chosen))?Number(t.chosen):t.chosen
      return parentPort.postMessage({ordered:t.ordered,total})
    }
    const list=[]
    if(n<=12) {
      const number=enumerateRange(n,m,first,count,E=>{list.push(E)})
      parentPort.postMessage({list,after:null,end:number<count})
    } else {
      if(!seq || first!==last)seq=require('./large.cjs').stream(n,m,after)
      let end=false
      for(let j=0;j<count;j++){
        const next=seq.next()
        if(next.done){end=true;break}
        list.push(next.value.edges)
        after=next.value.after
      }
      last=first+list.length
      parentPort.postMessage({list,after,end})
    }
  })
}
function search() {
  const {n,m,ms,origin}=workerData
  const memo=new Map()
  // Unknown is an algorithmic answer for this exact deterministic test.
  // Never use it to eliminate a node. Keep it private and volatile.
  const unknown=new Map()
  let index
  let queries=0
  function putMemo(key,value){
    if(memo.size>=workerData.maxMemo&&!memo.has(key))memo.delete(memo.keys().next().value)
    memo.set(key,value)
  }
  const remember=(key,value)=>{
    if(unknown.size>=12000)unknown.delete(unknown.keys().next().value)
    unknown.set(key,value)
  }
  parentPort.on('message',({task,delta})=>{
    for(const [key,reason,from] of delta)putMemo(key,[reason,from])
    const deadline=performance.now()+ms
    const saved=[], from={}, candidates=[]
    let hits=0, cross=0, avoided=0, derived=0, maxFull=0, wide=true
    const hooks={
      until:task.until,parallel:true,
      summary:{maxFull,wide},
      continue:()=>performance.now()<deadline && candidates.length<24,
      onOpen:E=>candidates.push(E),
      lookup(rank,R){
        const key=JSON.stringify([rank,R])
        let hit=memo.get(key)
        if(!hit && rank<=3){
          if(!index && ++queries===600){
            const items=[]
            for(const [k,[v,s]] of memo){
              const [d,words]=JSON.parse(k)
              if(d<=3 && words.length<=4)items.push([d,words,v,s])
              if(items.length>=3072)break
            }
            index=require('./transfer/index.cjs').createIndex(items,16384)
          }
          if(index){
            hit=index.lookupWithSource(rank,R)
            if(hit){derived++;putMemo(key,hit)}
          }
        }
        if(hit) {
          hits++
          if(hit[1]!==origin)cross++
          from[hit[1]]=(from[hit[1]]||0)+1
          return hit[0]
        }
        if(unknown.has(key)){avoided++;return 'unknown'}
      },
      record(rank,R,result){
        const key=JSON.stringify([rank,R])
        if(key.length>2048 || saved.length>=512)return
        putMemo(key,[result,origin])
        saved.push([key,result,origin])
      },
      onUnknown(rank,R){
        const key=JSON.stringify([rank,R])
        if(key.length<=2048)remember(key,true)
      }
    }
    const out=slice(n,m,task.edges,task.cursor,32768,hooks)
    maxFull=hooks.summary.maxFull;wide=hooks.summary.wide
    if(out.open!==candidates.length)throw Error('Missing unresolved pairings')
    parentPort.postMessage({index:task.index,key:task.key,...out,saved,from,hits,cross,candidates,avoided,derived,maxFull,wide})
  })
}
if(workerData.role==='plan')plan()
else search()
