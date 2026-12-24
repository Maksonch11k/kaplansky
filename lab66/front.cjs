'use strict'
const {createHash}=require('node:crypto')
const {createState}=require('../engine/state.cjs')
const assert=require('node:assert/strict')
const E=Array.from({length:40},(_,i)=>[0,i<38?i+1:i-35,i,(i===0||i>=38)?1:0])
function cursor(n,m,E,path){
  const hash=createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')
  return {v:4,path,hash}
}
const state=createState(40,40,true)
for(const e of E)state.add(...e)
state.seal()
const choices=[]
for(let j=2;j<40;j++)for(let q=1;q<40;q++)
  if(state.target[j*40+q]<0&&state.fits(1,j,0,q))choices.push([j,q])
assert.equal(choices.length,1479)
const cursors=choices.map((_,k)=>cursor(40,40,E,[k]))
function front(solver,iso){
  let byIso=0,bySibling=0
  const children=[]
  for(let k=0;k<choices.length;k++){
    const z=solver.slice(40,40,E,cursors[k],1,{local:true,iso})
    byIso+=z.stats.byIso||0
    bySibling+=z.stats.bySibling||0
    if(z.cursor?.path.length===2)children.push(choices[k])
  }
  return {byIso,bySibling,children}
}
module.exports={E,cursor,choices,front}
