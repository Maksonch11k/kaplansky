'use strict'
const fs=require('node:fs'),assert=require('node:assert/strict')
const hash=x=>require('crypto').createHash('sha256').update(x).digest('hex')
const cmp=(a,b)=>{for(let i=0;i<Math.min(a.length,b.length);i++)if(a[i]!=b[i])return a[i]-b[i];return a.length-b.length}
function mark({n,m,E},c){
 assert(c.v===4&&Array.isArray(c.path)&&c.path.every(i=>Number.isSafeInteger(i)&&i>=0))
 assert.equal(c.hash,hash(JSON.stringify(['turbo4',n,m,E,true,c.path])))
}
const groups=[]
const cold=process.env.SUITE==='streams'
const stars=process.env.SUITE==='stars'
function complete(){
 const xs=require('./inputs/stars.json'),count=Number(process.env.LIMIT||256)
 assert.equal(xs.length,256)
 assert(Number.isSafeInteger(count)&&count>=1&&count<=256)
 const map=new Map()
 for(const [j,x] of xs.slice(0,count).entries()){
  const source=Math.floor(j/64)+'-'+x.n+'x'+x.m
  if(!map.has(source))map.set(source,[])
  map.get(source).push({...x,source,j,from:null,until:null})
 }
 return [...map.values()].flat()
}
const rows=stars?complete():cold?require('./inputs/streams.json').flatMap(({id,xs})=>xs.map((x,j)=>({...x,source:id,j}))):['live63','hold63','cases63'].flatMap(source=>require('./inputs/'+source+'.json').map((x,j)=>({...x,source,j}))).filter(x=>x.source!=='hold63'||x.i!==103)
for(const x of rows){
 if(x.from)mark(x,x.from)
 if(x.until)mark(x,x.until)
 assert(cmp(x.from?.path||[],x.until?.path||[Infinity])<0)
 for(const y of rows.slice(0,rows.indexOf(x)))if(y.n===x.n&&y.m===x.m&&JSON.stringify(x.E)===JSON.stringify(y.E)){
 assert(cmp(x.until?.path||[Infinity],y.from?.path||[])<=0||cmp(y.until?.path||[Infinity],x.from?.path||[])<=0,'overlap '+x.i)
 }
 const id=cold||stars?x.source:x.source+'-'+x.n+'x'+x.m
 if(groups.at(-1)?.id!==id)groups.push({id,xs:[]})
 groups.at(-1).xs.push(x)
}
assert.equal(new Set(groups.map(x=>x.id)).size,groups.length)
for(const {xs} of groups)assert(xs.every(x=>x.n===xs[0].n&&x.m===xs[0].m&&Number.isSafeInteger(x.i)&&x.i>=0))
if(require.main===module){
 for(const copy of ['vA','vB','project','joint','vA30','joint30'].filter(f=>fs.existsSync(__dirname+'/'+f+'/native/kap.node'))){
  const solver=require('./'+copy+'/engine/turbo.cjs')
  for(const x of rows){
   let ok=false
   solver.enumerateRange(x.n,x.m,x.i,1,E=>{ok=JSON.stringify(E)===JSON.stringify(x.E)})
   assert(ok,x.source+' '+x.i)
  }
  console.log(copy,rows.length,hash(JSON.stringify(rows)),hash(fs.readFileSync(copy+'/native/kap.node')))
 }
}
module.exports={hash,cmp,mark,groups}
