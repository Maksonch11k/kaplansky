'use strict'
const assert=require('node:assert/strict')
const t=require(require('node:path').resolve('engine/turbo.cjs'))
assert.equal(t.backend,'native')
let count=0,byStart=0
for(const [n,m] of [[9,10],[10,10],[11,12],[12,14],[10,12]]){
  const size=Number(t.inventory(n,m).chosen)
  for(const first of [0,2562,Math.floor(size/3),size-512]){
    t.enumerateRange(n,m,first,512,E=>{
      const hit=t.earlierRoot(n,m,E)
      assert.equal(hit,withoutCache(E,n))
      const ref=t.slice(n,m,E,null,1,{local:true})
      assert.equal(hit,!!ref.stats.byStart)
      if(hit){
        assert.equal(ref.tests,1)
        assert(ref.done&&!ref.open)
        const malformed=structuredClone(E)
        malformed[0][3]=0
        assert.equal(t.earlierRoot(n,m,malformed),false)
      }
      count++;byStart+=hit
    })
  }
}
assert.equal(count,10240)
assert.equal(byStart,6959)
console.log({count,byStart})

// Independent of the one-entry and compact caches. Use the same ordered
// list of bounded permutations, plus the sibling inversion shortcut.
function withoutCache(E,n){
  const f=E.map(e=>e[3]),cols=E.map(e=>e[1])
  const counts=cols.map(j=>cols.filter(v=>v===j).length)
  const next=cols.map((j,i)=>{
    const k=cols.findIndex((v,p)=>p!==i&&v===j)
    return k<0?n:k
  })
  for(let i=0;i<n;++i)if(!f.includes(i)){
    for(let j=0;j<i;++j)if(!f.includes(j)&&f[i]===f[j]&&next[i]<next[j])return true
  }
  const list=require(require('node:path').resolve('engine/plan.cjs')).symmetries(f,4096,counts.map(c=>c===1))
  for(const perm of list){
    const labels=new Map()
    for(let i=0;i<n;++i){
      const c=cols[perm[i]]
      if(!labels.has(c))labels.set(c,labels.size+1)
      if(labels.get(c)<cols[i])return true
      if(labels.get(c)>cols[i])break
    }
  }
  return false
}
