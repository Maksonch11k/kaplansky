const plan=require('../../engine/plan.cjs')
const stars=[]
plan.generate(6,10,e=>stars.push(e))
console.log(JSON.stringify(stars))

