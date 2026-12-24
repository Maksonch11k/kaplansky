'use strict'
// A root stays one proof unit even while its pending DFS intervals run in parallel.
// All DFS boundaries are exact cursors. The float positions are display-only.
const {addLog}=require('./engine/progress7.cjs')
const complete=r=>r.status==='excluded'||r.status==='open'
const finite=x=>Number.isSafeInteger(x)&&x>=0
function cmp(a,b){
  for(let i=0;i<Math.min(a.length,b.length);i++)if(a[i]!==b[i])return a[i]<b[i]?-1:1
  return a.length-b.length
}
function initTask(task){
  if(task.parts)return task
  task.parts=[{key:0,cursor:task.cursor||null,until:null,lo:0,hi:1}]
  delete task.cursor
  task.nextKey=1
  return task
}
function checkTask(task){
  if(!task.parts)return
  const p=task.parts
  if(!Array.isArray(p)||!p.length||!finite(task.nextKey)||new Set(p.map(x=>x.key)).size!==p.length)
    throw Error('Повреждены номера частей')
  for(let i=0;i<p.length;i++){
    const t=p[i],before=p[i-1]
    if(!finite(t.key)||t.key>=task.nextKey||!(t.lo>=0&&t.lo<=t.hi&&t.hi<=1)||
       t.until&&(!t.cursor||cmp(t.cursor.path,t.until.path)>=0)||
       before&&(!before.until||!t.cursor||cmp(before.until.path,t.cursor.path)>0))
      throw Error('Пересечение или неверные границы частей')
  }
}
function makeGroups(r){
  const total=r.total??r.plannedTotal
  if(!total||r.groups)return
  const n=BigInt(total)
  const span=n<=64n?1n:(n+31n)/32n
  const size=Number(span)
  const list=[]
  const sources=Object.keys(r.reuse.rootSources||{})
  const entire=r.done>0 && r.reuse.roots===r.done
  for(let start=0n;start<n;start+=span){
    const end=start+span>n?n:start+span
    const to=v=>v>BigInt(Number.MAX_SAFE_INTEGER)?String(v):Number(v)
    // Only the overall counter was persisted before the first parallel build.
    const active=r.tasks.reduce((k,x)=>k+(BigInt(x.index)>=start&&BigInt(x.index)<end?1:0),0)
    const closed=Math.max(0,Math.min(r.generated,Number(end))-Number(start))-active
    list.push({first:to(start+1n),last:to(end),count:to(end-start),closed,
      finished:closed,extra:0,tests:0,depth:0,reused:entire?closed:0,
      source:entire&&closed&&sources.length===1?sources[0]:null})
  }
  r.groups={size,list}
}
function prepare(r){
  if(r.legacyTests===undefined)r.legacyTests=r.tests
  for(const t of r.tasks){
    initTask(t)
    if(!r.links71)continue
    for(const p of t.parts){
      if(p.cursor?.v!==71||p.section!==undefined)continue
      const {slice}=require('./engine/hierarchy7.cjs')
      const pos=slice(Math.min(r.n,r.m),Math.max(r.n,r.m),t.edges,p.cursor,1,
                      {parallel:true,positionOnly:true,until:p.until})
      recordPosition(p,pos)
    }
  }
  makeGroups(r)
}
function group(r,index){return r.groups.list[Math.floor(index/r.groups.size)]}
function reused(r,index,source){
  const b=group(r,index)
  b.closed++;b.finished++
  b.source=!b.reused?source:b.source===source?source:'Несколько размеров'
  b.reused++
}
function selectCuts(cuts,count,lo,hi){
  const picked=[]
  let work=[{a:0,b:cuts.length,lo,hi}]
  while(picked.length<count&&work.length){
    work.sort((a,b)=>(b.hi-b.lo)-(a.hi-a.lo) || b.b-b.a-(a.b-a.a))
    const {a,b,lo,hi}=work.shift()
    const mid=(lo+hi)/2
    let j=(a+b)>>1
    for(let i=a;i<b;i++){
      if(Math.abs(cuts[i].pos-mid)<Math.abs(cuts[j].pos-mid))j=i
    }
    const p=cuts[j].pos
    if(a<j)work.push({a,b:j,lo,hi:p})
    if(j+1<b)work.push({a:j+1,b,lo:p,hi})
    picked.push(j)
  }
  return picked.sort((a,b)=>a-b).map(i=>cuts[i])
}
function recordPosition(piece,msg){
  piece.lo=Math.min(piece.hi,Math.max(piece.lo,msg.pos))
  if(piece.lo===0&&Number.isFinite(msg.logPos))
    piece.logPos=Math.max(piece.logPos??-Infinity,msg.logPos)
  else delete piece.logPos
  piece.section=msg.local||null
}
function advance(r,task,piece,msg){
  const b=group(r,task.index)
  const parts=task.parts
  const i=parts.indexOf(piece)
  if(i<0)throw Error('Неизвестный отрезок')
  b.tests+=msg.tests
  b.depth=Math.max(b.depth,msg.stats.maxDepth)
  if(msg.done){
    parts.splice(i,1)
    b.finished++
    if(!parts.length)b.closed++
    return
  }
  if(!msg.cursor || !Number.isFinite(msg.pos)||piece.cursor&&cmp(piece.cursor.path,msg.cursor.path)>=0||
     piece.until&&cmp(msg.cursor.path,piece.until.path)>=0)throw Error('Потерян порядок обхода')
  piece.cursor=msg.cursor
  if(r.links71||r.lazy72)recordPosition(piece,msg)
  else piece.lo=Math.min(piece.hi,Math.max(piece.lo,msg.pos))
  const pending=r.tasks.reduce((v,t)=>v+t.parts.length,0)
  const target=r.workers===1?1:Math.ceil(r.workers*1.6)
  // Never split an assigned interval. Each returned cursor is the first
  // unvisited node. Partition only that suffix in the same DB transaction.
  if(pending>=target||!msg.cuts.length||r.tasks.length>=r.workers)return
  const limit=Math.min(msg.cuts.length,target-pending,Math.max(1,Math.ceil(target/r.tasks.length)-parts.length),7)
  const cuts=selectCuts(msg.cuts,limit,piece.lo,piece.hi)
  const more=[]
  let left=piece
  for(const cut of cuts){
    if(cmp(left.cursor.path,cut.cursor.path)>=0||left.until&&cmp(cut.cursor.path,left.until.path)>=0)
      throw Error('Граница разбиения вне исходного отрезка')
    const p=Math.min(left.hi,Math.max(left.lo,cut.pos))
    const next={key:task.nextKey++,cursor:cut.cursor,until:left.until,lo:p,hi:left.hi}
    left.until=cut.cursor
    left.hi=p
    left=next
    more.push(next)
  }
  parts.splice(i+1,0,...more)
  b.extra+=more.length
  checkTask(task)
}
function waiting(r,pool){
  const busy=new Set(pool.flatMap(w=>w.batch?.map(x=>x.piece)??[w.task]))
  const order=[]
  // Include already assigned pieces in each root's quota. A worker returning
  // early must not keep stealing slots from a different long-running root.
  for(const task of r.tasks){
    const waiting=task.parts.filter(p=>!busy.has(p))
    let assigned=task.parts.length-waiting.length
    for(const piece of waiting)order.push({task,piece,assigned:assigned++})
  }
  // Return to the earliest unfinished roots. A slice boundary is a
  // checkpoint, not a reason to rotate across the entire queue.
  order.sort((x,y)=>x.assigned-y.assigned||x.task.index-y.task.index)
  return order
}
function sample(a,key,tests,done,remaining){
  if(!a||a.r.status!=='running')return {rate:null,eta:null}
  const now=performance.now()/1000
  const meters=a.meters??=new Map()
  if(!meters.has(key))meters.set(key,[])
  const q=meters.get(key)
  while(q.length>1&&q[1].time<now-60)q.shift()
  if(!q.length||now-q[q.length-1].time>=0.95)q.push({time:now,tests,done})
  const base=q[0],dt=now-base.time
  const rate=dt>=1?Math.max(0,tests-base.tests)/dt:null
  // Hide a rough extrapolation until the view has observed progress for 8s.
  const delta=done-base.done
  const eta=dt>=8&&delta>0&&remaining>0&&rate>0?Math.ceil(remaining*dt/delta):null
  return {rate,eta:Number.isFinite(eta)?eta:null}
}
// Sum closed gaps left to right. Subtracting the whole pending length
// from one would turn a perfectly valid 1e-40 prefix into exactly zero.
function coverage(parts){
  let end=0,amount=0
  for(const p of parts){
    amount+=Math.max(0,p.lo-end)
    end=p.hi
  }
  return Math.min(1-Number.EPSILON,amount+(1-end))
}
function tracks(r,a){
  if(!r.groups)return {tracks:[],fraction:complete(r)?1:null,eta:null,recentRate:null}
  const {size,list}=r.groups
  const rows=list.map(b=>({...b,busy:0,active:0,partial:0}))
  let tiny=-Infinity
  for(const t of r.tasks){
    const g=rows[Math.floor(t.index/size)]
    g.active++
    const amount=coverage(t.parts)
    g.partial+=amount
    if(r.links71||r.lazy72){
      // A section belongs to a single cursor. Never average unrelated
      // subtrees, and don't alternate between workers on every poll.
      const piece=t.parts[0]
      if(g.count===1&&piece.section)
        g.section={prefix:piece.section.prefix,fraction:piece.section.fraction,part:piece.key}
      if(!amount&&Number.isFinite(piece.logPos)){
        g.tiny=addLog(g.tiny??-Infinity,piece.logPos)
        tiny=addLog(tiny,piece.logPos)
      }
    }
  }
  if(a)for(const w of a.pool)if(w.task!==null)rows[Math.floor(w.root/size)].busy++
  let progressed=0
  const tracks=rows.map((g,i)=>{
    const count=Number(g.count), done=g.closed===count
    const amount=g.closed+g.partial
    progressed+=amount
    const status=done?(g.reused===count?'reused':'done'):
      g.busy?'running':g.active&&['paused','stopped','error'].includes(r.status)?r.status:'waiting'
    const {rate,eta}=sample(a,i,g.tests,amount,count-amount)
    return {first:g.first,last:g.last,label:g.first===g.last?'№ '+g.first:g.first+'–'+g.last,
      status,fraction:done?1:Math.min(1-Number.EPSILON,amount/count),
      ...(!amount&&Number.isFinite(g.tiny)?{logFraction:g.tiny-Math.log10(count)}:{}),
      ...(g.section?{section:g.section}:{}),
      partsDone:g.finished,partsTotal:typeof g.count==='string'?String(BigInt(g.count)+BigInt(g.extra)):g.count+g.extra,
      busy:g.busy,tests:r.legacyTests&&!g.tests&&g.reused<g.closed?null:g.tests,eta:done?0:eta,rate:done?null:rate,depth:g.depth||null,
      source:g.source,rootsDone:g.closed,rootsTotal:g.count,reused:g.reused}
  })
  const total=Number(r.total??r.plannedTotal)
  const {rate,eta}=sample(a,-1,r.tests,progressed,total-progressed)
  return {tracks,fraction:complete(r)?1:Math.min(1-Number.EPSILON,progressed/total),
    ...(!progressed&&!complete(r)&&Number.isFinite(tiny)?{logFraction:tiny-Math.log10(total)}:{}),
    eta:complete(r)?0:eta,recentRate:rate}
}
module.exports={prepare,makeGroups,initTask,checkTask,reused,waiting,tracks,advance}
