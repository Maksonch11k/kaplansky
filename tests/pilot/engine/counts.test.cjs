'use strict'
// Compare the polynomial cycle-index algorithm with canonical maps, and
// compare both with direct iteration over small labelled injections.
const assert=require('node:assert/strict')
const {counts}=require('./counts.cjs')
const {inventory,generate}=require('./roots.cjs')
const {createHash}=require('node:crypto')

function direct(n,m) {
  // Avoid the recurrence, cycle index, tree codes, and quotient formula
  // used by counts.cjs. Enumerate named maps and canonical colour blocks.
  const f=[],colors=[],busy=new Set(),orbits=new Set(),keys=new Map()
  const perms=[]
  function permute(free,order) {
    if(!free.length){perms.push(order);return}
    for(const j of free)permute(free.filter(x=>x!==j),order.concat(j))
  }
  permute(Array.from({length:n},(_,i)=>i),[])
  const answer={chosen:0,ordered:0,raw:0,compressed:0}
  function visit(p,b) {
    if(p===n) {
      // The assignment is forbidden iff following arrows of some one
      // colour returns to the starting vertex.
      for(let i=0;i<n;i++) {
        let q=f[i]
        for(let l=0;l<n && colors[q]===colors[i];l++,q=f[q])if(q===i)return
      }
      const code=f.join('')
      let use=keys.get(code)
      if(use===undefined) {
        const canonical=perms.map(a=>a.map(i=>a.indexOf(f[i])).join('')).sort()[0]
        if(!orbits.has(canonical)){orbits.add(canonical);use=true}
        else use=false
        keys.set(code,use)
      }
      answer.raw++
      if(use)answer.compressed++
      let marked=0
      for(let i=0;i<n;i++) {
        const paired=f[f[i]]===i
        const extra=f.filter(y=>y===i).length>1
        if(!paired || extra)marked++
      }
      if(marked*m>=3*n) {
        answer.ordered++
        if(use)answer.chosen++
      }
      return
    }
    for(let q=0;q<n;q++)if(q!==p)for(let z=0;z<=b&&z<m-1;z++) {
      const slot=z*n+q
      if(busy.has(slot))continue
      f.push(q)
      colors.push(z)
      busy.add(slot)
      visit(p+1,Math.max(b,z+1))
      busy.delete(slot)
      colors.pop()
      f.pop()
    }
  }
  visit(0,0)
  return Object.fromEntries(Object.entries(answer).map(([k,v])=>[k,String(v)]))
}

function compare(n,m) {
  const {chosen,ordered,raw,compressed}=inventory(n,m)
  const expected={chosen,ordered,raw,compressed}, result=counts(n,m)
  assert.deepEqual(result,expected,n+'x'+m)
  if(n<=5 && n>=3 && n*m%2===0)assert.deepEqual(result,direct(n,m),n+'x'+m)
}
function rootDigest(n,m) {
  const h=createHash('sha256')
  generate(n,m,(e,w)=>{h.update(JSON.stringify(e)+' '+String(w)+'\n')})
  return h.digest('hex')
}
const sixth=rootDigest(6,7)
for(const m of [8,9,10,11,15,100])assert.equal(rootDigest(6,m),sixth)
assert.notEqual(rootDigest(6,6),sixth)
assert.equal(rootDigest(7,8),rootDigest(7,10))
assert.equal(rootDigest(7,12),rootDigest(7,100))
assert.notEqual(rootDigest(7,10),rootDigest(7,12))
console.log('Identical root lists within each size class checked on 6 and 7 rows.')
let tested=0
for(let n=1;n<=12;n++) {
  for(const m of new Set([n,n+1,n+2,Math.floor(1.5*n),Math.ceil(1.5*n),2*n,100])) {
    compare(n,m)
    tested++
  }
}
if(process.argv.includes('--extended')) {
  compare(13,14)
  tested++
}
assert.throws(()=>counts(10,6))
assert.throws(()=>counts(0,4))
assert.throws(()=>counts(3,3.5))
assert.equal(counts(6,10).chosen,'3268')
assert.equal(counts(7,10).chosen,'32839')
assert.equal(counts(16,20).chosen,'3216846337448500')
assert.equal(counts(32,36).chosen,'678677451777748782963682308518810747731')
console.log(tested+' catalogue comparisons passed, with direct labelled checks for 3 to 5 rows.')
for(const n of [12,16,24,32]) {
  const t=performance.now(), value=counts(n,n+4)
  console.log(n+'x'+(n+4),value.chosen,'starts in',Math.round(performance.now()-t),'ms')
}
