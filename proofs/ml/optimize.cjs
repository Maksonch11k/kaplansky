'use strict'
const {compile}=require('./hist.cjs')
const args=process.argv.slice(2),keys=args.slice(1)
const all=keys.map(f=>compile(require('./hist-'+f+'.json')))
let seed=12345678
function rand(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/2**32}
const base=all.map(f=>f([14,2,4,20,19])),k=Number(args[0])
console.log('sizes',keys,'base',base)
let best=Infinity,top,weights=[],scores=base.slice()
for(let i=0;i<6000;i++){
 const w=Array.from({length:5},()=>Math.floor(61*rand()))
 const vals=all.slice(0,k).map(f=>f(w))
 const v=vals.reduce((s,x,j)=>s+x/base[j],0)
 if(v<best){best=v;top=w}
 for(let j=0;j<k;j++)if(vals[j]<scores[j]){scores[j]=vals[j];weights[j]=w}
}
for(const w of [top,...weights])if(w)console.log(JSON.stringify(w),JSON.stringify(all.map(f=>f(w))))
