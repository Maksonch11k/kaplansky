'use strict'
const fs=require('fs'), assert=require('assert/strict')
const sha=s=>require('crypto').createHash('sha256').update(s).digest('hex')
const ref=process.env.REF, base=ref+'/lab/results64/joint64/'
const sol=require(ref+'/engine/turbo.cjs'),{execFileSync}=require('child_process')
const lines=f=>fs.readFileSync(f,'utf8').trim().split('\n')
const old=lines(base+'release/all-1.jsonl').map(JSON.parse)
const id=t=>[t.n,t.m,t.i].join('-')
const known=new Set(old.map(id))
for(const line of lines(base+'release/independent.in'))known.add(line.split(' ').slice(0,3).join('-'))
for(const t of require('./data/streams.json').flatMap(x=>x.xs))known.add(id(t))
for(const item of require(ref+'/lab/holdout64-used.json'))known.add(item)
for(const item of require(ref+'/lab/holdout64.json'))known.add(id(item))
const sets=[]
function test(n,m,i,edges){
 const E=[];while(edges.length)E.push(edges.splice(0,4))
 return {n,m,i,E}
}
const dev=old.map(({n,m,i,edges})=>test(n,m,i,edges))
for(const [n,m,count] of [[6,12,64],[7,10,64],[8,8,128]]){
 const pool=[]
 if(n<8){
   let i=0, rows=new Map()
   sol.generate(n,m,E=>{if(Math.max(...E.map(e=>e[1]))===3)rows.set(i,E);i++})
   const input=Array.from(rows,([j,E])=>[n,m,j,n,...E.flat()].join(' ')).join('\n')+'\n'
   for(let line of execFileSync('./rank',{input,encoding:'utf8'}).trim().split('\n')){
     const i=+line.split(' ')[1];pool.push({n,m,i,E:rows.get(i)})
   }
 }else{
   const eligible=new Set(lines(base+'selection/8x8.screen').map(JSON.parse).filter(t=>!t.done).map(t=>t.i))
   for(let line of lines(base+'selection/8x8.in')){
     const [a,b,i,d,...edges]=line.split(' ').map(Number)
     if(eligible.has(i))pool.push(test(n,m,i,edges))
   }
 }
 const ordered=pool.filter(t=>!known.has(id(t))).map(t=>[sha('proof-stream-65/v1/'+id(t)),t]).sort((a,b)=>a[0]<b[0]?-1:1)
 assert(ordered.length>=count)
 const xs=ordered.slice(0,count).map(x=>x[1])
 console.log(n,m,pool.length,ordered.length,count)
 sets.push(xs)
}
let sample=[]
for(let j=0;j<64;j++)sample.push(sets[0][j],sets[2][2*j],sets[1][j],sets[2][2*j+1])
assert.equal(new Set(sample.map(id)).size,256)
for(let [f,s] of Object.entries({train:dev,stars:sample,pilot:dev.filter(t=>t.joint!==0).filter((t,i)=>[0,1,2,3,5,6,7,9,10,12,17,20,24,33,40,47,51,52,55,59,61,65,68,72,74,79,80,83,85,87,90,91].includes(i))})){
 fs.writeFileSync('data/'+f+'.json',JSON.stringify(s))
 fs.writeFileSync('data/'+f+'.in',s.map(({n,m,i,E})=>[n,m,i,n,...E.flat()].join(' ')).join('\n')+'\n')
}
