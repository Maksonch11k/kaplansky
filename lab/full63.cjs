'use strict'
// Full native traversal with no direct support-size shortcut in Jobs.
// No built-in cubic proof, deadlines, user data or SQLite history.
const path=require('node:path')
const assert=require('node:assert/strict')
const roots=[path.resolve(process.argv[2]),path.join(__dirname,'..')]
const rounds=Number(process.argv[3]||3)
const shapes=process.argv.slice(4)
const load=root=>({
  version:require(path.join(root,'package.json')).version,
  solver:require(path.join(root,'engine/turbo.cjs')),
  archive:require(path.join(root,'transfer/archive.cjs')),
  native:require(path.join(root,'engine/backend.cjs')).native
})
const engines=roots.map(load)
if(!shapes.length)shapes.push('3x10','3x12','3x14','3x16','3x18','4x10','4x11','5x8')
for(const dim of shapes){
  const [n,m]=dim.split('x').map(Number)
  for(let round=0;round<rounds;round++){
    for(let i=0;i<2;i++){
      const {native,solver,archive,version}=engines[(round+i)%2]
      native.reset()
      assert.equal(archive.attach(native),383271)
      let nodes=0,starts=0
      const t=performance.now()
      solver.generate(n,m,E=>{
        ++starts
        let cursor=null
        do{
          const z=solver.slice(n,m,E,cursor,65536,{local:true})
          assert(!z.open&&!z.samples.length)
          assert.equal(z.done,!z.cursor)
          nodes+=z.tests
          cursor=z.cursor
        }while(cursor)
      })
      const ms=performance.now()-t
      assert.equal(starts,Number(solver.inventory(n,m).chosen))
      console.log(JSON.stringify({version,round,n,m,nodes,ms,starts,open:0}))
    }
  }
}
