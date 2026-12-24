'use strict'
// Use only v6.2.1 to find eligible stars. Hash ordering is independent of CPU.
const {execFileSync}=require('node:child_process'),fs=require('node:fs'),path=require('node:path')
const {createHash}=require('node:crypto'),assert=require('node:assert/strict')
const ref=path.resolve(process.argv[2]),rank=path.resolve(process.argv[3])
assert.equal(require(ref+'/package.json').version,'6.2.1')
const solver=require(ref+'/engine/turbo.cjs')
const used=new Set(require('../../holdout64-used.json'))
for(const {n,m,i} of require('../../holdout64.json')){assert(Number.isInteger(i));used.add([n,m,i].join('-'))}
for(const set of ['all','blind']){
 const input=fs.readFileSync(path.resolve(__dirname,'../../../joint64/tests/'+set+'.in'),'utf8').trim().split('\n')
 for(const line of input)used.add(line.split(' ').slice(0,3).join('-'))
}
for(const [n,m]of [[6,12],[7,10]]){
 let i=0
 const rows=new Map()
 solver.generate(n,m,E=>{
    const j=i++
    if(Math.max(...E.map(e=>e[1]))!==3)return
    rows.set(j,[n,m,j,n,...E.flat()].join(' '))
 })
 assert.equal(i,Number(solver.inventory(n,m).chosen))
 const ids=execFileSync(rank,[],{input:[...rows.values()].join('\n')+'\n',encoding:'utf8'}).trim().split('\n')
 const selected=[]
 for(const line of ids){
    const [a,j]=line.split(' ').map(Number)
    assert(a===n&&rows.has(j))
    const key=[n,m,j].join('-')
    if(!used.has(key))selected.push([createHash('sha256').update('hold-joint-0317/'+key).digest('hex'),j])
 }
 console.error(n,m,i,rows.size,ids.length,selected.length)
 assert(selected.length>=16)
 for(const [,j]of selected.sort().slice(0,16))console.log(rows.get(j))
}
