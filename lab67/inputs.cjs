'use strict'
const fs=require('node:fs'),path=require('node:path')
const rows=fs.readFileSync(path.join(__dirname,'fixtures.tsv'),'utf8').trim().split(/\r?\n/).map((s,i)=>{
  const [code,r]=s.split('\t')
  const seed=Array.from({length:r.length/2},(_,j)=>[0,j<Number(code[0])?1:2,Number(r[j*2]),Number(r[j*2+1])])
  return {id:i+1,code,seed}
})
module.exports={rows,control:require('./intervals.json')}
