'use strict'
// Replay the complete 5x14 and 6x12 catalogues and the k=4 rank-two screen.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {execFileSync}=require('node:child_process')
const {enumerateRange,inventory}=require('../../../../engine/turbo.cjs')
const program=path.resolve(process.argv[2])
const lines=file=>fs.readFileSync(path.join(__dirname,file),'utf8').trim().split(/\r?\n/)
for(const [n,m]of [[5,14],[6,12],[8,8]]){
 const stem=n+'x'+m
 let i=0,all=[],list=[]
 const chosen=Number(inventory(n,m).chosen)
 enumerateRange(n,m,0,chosen,E=>{
  const j=i++,leaves=Math.max(...E.map(e=>e[1]))
  if(n!==8||leaves===3){
    const row=[n,m,j,n,...E.flat()].join(' ')
    if(n!==8)all.push(row)
    if(leaves===3&&n!==6)list.push(row)
  }
 })
 assert.equal(i,chosen)
 if(n!==8)assert.deepEqual(all,lines(stem+'.hi'))
 if(n!==6){
   const out=execFileSync(program,[],{input:list.join('\n')+'\n',encoding:'utf8',maxBuffer:8<<20})
   const selected=out.trim().split(/\r?\n/)
   assert.deepEqual(selected,lines(stem+'.in'))
   console.log(stem,i,list.length,selected.length)
 }else console.log(stem,i)
}
