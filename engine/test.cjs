'use strict'
// Run with node engine/test.cjs from general_web. No packages or service needed.
const assert=require('node:assert/strict')
const {createHash}=require('node:crypto')
const {inventory,generate,enumerateRange,slice,solveRelations}=require('./index.cjs')
const clone=x=>JSON.parse(JSON.stringify(x))

// These SHA-256 values were computed directly with roots.generate in the
// unmodified Round13 bundle, over all roots and their labelled weights.
const reference=[
  [6,10,3268,'1402420','f94674067953013b0ea8cc6e9b8aa8987c0e26a7b075d25e88bcab9b2200dbf2'],
  [7,10,32839,'104510916','4f78bfb94f36d7a736ea8939c8583b2f3f6070b4e951f44d654cf0ef28445317']
]
function show(E,w){return JSON.stringify(E)+' '+w+'\n'}
function verifyOrder() {
  for(const [n,m,count,ordered,digest] of reference) {
    const inv=inventory(n,m)
    assert.equal(inv.chosen,String(count))
    assert.equal(inv.ordered,ordered)
    const all=[], hash=createHash('sha256')
    let sum=0n
    generate(n,m,(E,w)=>{
      assert(w>=BigInt(n*(n-1)))
      const s=show(E,w)
      all.push(s)
      sum+=w
      hash.update(s)
    })
    assert.equal(hash.digest('hex'),digest)
    assert.equal(all.length,count)
    assert.equal(String(sum),ordered)
    let i=0
    while(i<count) {
      // Adjacent random-access chunks, crossing boundaries between maps.
      const k=n===6 ? 1 : 1+((17*i+5)%81)
      const length=enumerateRange(n,m,String(i),BigInt(k),(E,w)=>{
        assert.equal(show(E,w),all[i++])
      })
      assert(length>0)
    }
    assert.equal(i,count)
    assert.equal(enumerateRange(n,m,BigInt(count),1,assert.fail),0)
    assert.equal(enumerateRange(n,m,0,0,assert.fail),0)
    assert.equal(enumerateRange(n,m,0,10,()=>false),1)
    console.log(n+'x'+m+': all '+count+' starts reproduce the reference order and weights')
  }
}

function edgeAt(n,m,first=0) {
  let E
  assert.equal(enumerateRange(n,m,first,1,e=>{E=e}),1)
  return E
}
function merge(out,stats) {
  for(const [name,v] of Object.entries(stats)) {
    out[name]=name==='maxDepth' ? Math.max(out[name]||0,v) : (out[name]||0)+v
  }
}
function segmented(n,m,E,limit,budgets,hooks={}) {
  const stats={}
  let cursor=null,k=0
  for(;;) {
    const budget=Math.min(limit-(stats.tests||0),budgets[k++%budgets.length])
    const result=slice(n,m,E,cursor,budget,hooks)
    assert(result.tests>0 && result.tests<=budget)
    assert.equal(result.tests,result.stats.tests)
    assert.equal(result.cursor===null,result.done)
    merge(stats,result.stats)
    cursor=clone(result.cursor)
    if(result.done || stats.tests===limit)return {stats,cursor}
  }
}
function verifyLarge() {
  for(const [n,m,chosen,ordered] of [
    [8,16,'424493','9842964880'],[10,6,'49938039','98651668492440'],
    [12,16,'22241963680','4884301001234006836']
  ]) {
    const inv=inventory(n,m)
    assert.equal(inv.chosen,chosen)
    assert.equal(inv.ordered,ordered)
    const last=BigInt(chosen)-1n
    const E=edgeAt(n,m,last)
    const block=[]
    assert.equal(enumerateRange(n,m,last-7n,20,e=>block.push(e)),8)
    assert.deepEqual(block[7],E)
    const run=segmented(n,m,E,50,[1,5,9])
    assert.deepEqual(run,segmented(n,m,E,50,[50]))
  }
  for(const [n,m] of [[8,16],[12,16],[128,3],[3,128]]) {
    assert.deepEqual(segmented(n,m,[],24,[1]),segmented(n,m,[],24,[24]))
  }
  // > 32 relations, generator names > 64. A redundant commutator
  // presentation on 65 generators leaves a large free quotient.
  assert.equal(solveRelations(65,Array(40).fill([1,2,-1,-2])),null)
  assert.equal(solveRelations(65,[[65]]),'failed')
  assert.equal(solveRelations(2,[[1,2,-1,2,2]]),'solvable')
  assert.equal(solveRelations(2,[[1,2,-1,-2]]),'solvable')
  console.log('Large indices, arrays and presentations passed')
}
function verifyChecks() {
  for(const [n,m] of [[1,10],[2,8],[6,2],[5,11]]) {
    assert.equal(inventory(n,m).chosen,'0')
    assert.equal(enumerateRange(n,m,0,1,assert.fail),0)
    assert.equal(slice(n,m,[],null,1).tests,0)
  }
  for(const args of [[0,2],[6,-1],[3.5,2],[1,2**32]])assert.throws(()=>inventory(...args))
  assert.throws(()=>solveRelations(3,[[4]]))
  assert.throws(()=>solveRelations(3,[[1,2,-1]]))
  assert.throws(()=>solveRelations(2,[]))
  assert.throws(()=>slice(4,4,[[0,1,0,0]],null,1))
  assert.throws(()=>slice(4,4,[[0,1,0,1],[0,2,0,2]],null,1))
  assert.throws(()=>slice(4,4,[],null,0))
  assert.throws(()=>enumerateRange(4,4,-1,2,assert.fail))
  assert.throws(()=>enumerateRange(4,4,Number.MAX_SAFE_INTEGER+1,1,assert.fail))
  const E=edgeAt(6,10,1)
  const a=slice(6,10,E,null,500,{continue:()=>false})
  assert.equal(a.tests,1)
  assert.equal(a.done,false)
  assert.deepEqual(a,slice(6,10,E,null,1))
  assert.throws(()=>slice(6,10,edgeAt(6,10,2),a.cursor,1))
  assert.throws(()=>slice(6,8,E,a.cursor,1))
  assert.throws(()=>slice(6,10,E,{...a.cursor,hash:'invalid'},1))
  const broken=clone(a.cursor)
  broken.path[0]++
  assert.throws(()=>slice(6,10,E,broken,1))
  assert.deepEqual(segmented(6,10,E,500,[1,7,23,4]),segmented(6,10,E,500,[500]))
  console.log('Validation, cursor recovery and cooperative pause passed')
}

// Recorded against Round13.calculate(mode=any, maxTail=10000). The first
// four rectangles are fully visited. Last three rows are node prefixes.
// expected = [roots, tests, failed, solvable, collision, byMap, byPair].
const results=[
  [3,6,[6,100,2,52,23,1,4]],
  [4,4,[33,155,0,81,43,0,7]],
  [5,4,[166,1787,14,605,856,0,26]],
  [6,3,[135,211,2,105,81,0,0]],
  [6,10,[2,10000,501,2369,6220,0,107]],
  [7,10,[2,10000,16,1531,8058,0,0]],
  [6,8,[2,10000,304,2747,5886,32,85]]
]
function verifySearch() {
  const cache=new Map()
  let transfers=0
  for(const [n,m,expected] of results) {
    const label=n+'x'+m
    let cross=0, roots=0, left=10000
    const stats={}
    const hooks={
      lookup(rank,R) {
        const hit=cache.get(JSON.stringify([rank,R]))
        if(hit && hit.from!==label)cross++
        return hit?.value
      },
      record(rank,R,value) {
        const id=JSON.stringify([rank,R])
        assert(!cache.has(id))
        assert.equal(solveRelations(rank,R),value)
        assert.equal(JSON.stringify([rank,R]),id)
        cache.set(id,{from:label,value})
      },
      onOpen:assert.fail
    }
    generate(n,m,E=>{
      roots++
      const original=JSON.stringify(E)
      const warm=segmented(n,m,E,left,n<6 ? [1] : [1,8,121,13,87],hooks)
      const cold=segmented(n,m,E,left,[left])
      assert.equal(JSON.stringify(E),original)
      merge(stats,warm.stats)
      warm.stats.memoHits=warm.stats.memoStores=0
      assert.deepEqual(warm,cold)
      left-=warm.stats.tests
      if(!left)return false
      assert.equal(warm.cursor,null)
    })
    const {tests,failed,solvable,collision,byMap,byPair,open}=stats
    assert.deepEqual([roots,tests,failed,solvable,collision,byMap,byPair],expected)
    assert.equal(open,0)
    if(left)assert.equal(String(roots),inventory(n,m).chosen)
    console.log(label+': '+tests+' nodes, '+cross+' cross-size hits, '+(left?'full traversal':'prefix'))
    transfers+=cross
  }
  assert(transfers>0)
  console.log(cache.size+' proofs recomputed independently of size, '+transfers+' transfers')
}

function verifyUnknown() {
  const unknown=new Set()
  let hits=0
  const hooks={
    onUnknown(rank,R) {
      const key=JSON.stringify([rank,R])
      assert.equal(solveRelations(rank,R),null)
      unknown.add(key)
    },
    lookup(rank,R) {
      if(unknown.has(JSON.stringify([rank,R]))) {
        hits++
        return 'unknown'
      }
    }
  }
  const E=edgeAt(6,10,1)
  const cold=segmented(6,10,E,900,[900])
  for(let i=0;i<2;++i) {
    const warm=segmented(6,10,E,900,[43,17,90],hooks)
    warm.stats.memoHits=warm.stats.memoStores=0
    assert.deepEqual(warm,cold)
  }
  assert(unknown.size>0 && hits>0)
  console.log(unknown.size+' inconclusive presentations, '+hits+' hits without branch pruning')
}

// Exercise candidate export with an isolated copy of the traversal where
// both mathematical predicates are replaced by "unknown". This test never
// contributes to the actual mathematical run or its transferable cache.
function verifyOpenExport() {
  const path=require.resolve('./index.cjs')
  const saved=require.cache[path]
  const group=require('./group.cjs'), openings=require('./openings.cjs')
  const {reject}=group, {examine}=openings
  let tree
  try {
    group.reject=()=>false
    openings.examine=()=>({fits:()=>true})
    delete require.cache[path]
    tree=require('./index.cjs')
  } finally {
    group.reject=reject
    openings.examine=examine
    require.cache[path]=saved
  }
  const E=edgeAt(4,4), all=[]
  const a=tree.slice(4,4,E,null,1000,{onOpen:F=>all.push(F)})
  assert(a.done)
  assert.equal(a.open,9)
  assert.equal(all.length,a.open)
  assert.equal(new Set(all.map(v=>JSON.stringify(v))).size,a.open)
  assert.deepEqual(a.samples,all.slice(0,3))
  const resumed=[]
  let cursor=null
  do {
    const b=tree.slice(4,4,E,cursor,1,{onOpen:F=>resumed.push(F)})
    cursor=clone(b.cursor)
  } while(cursor)
  assert.deepEqual(resumed,all)
  console.log('All 9 synthetic terminal candidates exported in order, even after 1-node resumes')
}

verifyOrder()
verifyLarge()
verifyChecks()
verifySearch()
verifyUnknown()
verifyOpenExport()
console.log('Engine checks passed')
