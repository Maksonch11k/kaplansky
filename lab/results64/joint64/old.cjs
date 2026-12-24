const root=process.argv[2],fs=require('fs')
const {native}=require(root+'/engine/backend.cjs'),solver=require(root+'/engine/turbo.cjs')
const assert=require('node:assert/strict')
for(const line of fs.readFileSync(process.argv[3],'utf8').trim().split('\n')){
 const [n,m,i,d,...edges]=line.split(' ').map(Number)
 let E
 solver.enumerateRange(n,m,i,1,q=>E=q)
 assert(E&&E.length===d)
 assert.deepEqual(E.flat(),edges)
 native.reset()
 assert.equal(require(root+'/transfer/archive.cjs').attach(native),383271)
 let cursor=null,start=process.cpuUsage(),cpu,total=0
 do{
  const result=solver.slice(n,m,E,cursor,16384,{local:true})
  assert(!result.open&&!result.samples.length)
  cursor=result.cursor;total+=result.tests
  const p=process.cpuUsage(start)
  cpu=(p.system+p.user)/1e6
 }while(cursor&&cpu<Number(process.argv[4]||30))
 console.log(JSON.stringify({n,m,i,total,cpu,done:!cursor,cursor}))
}
