'use strict'
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {execFileSync}=require('node:child_process')
const work=fs.mkdtempSync(path.join(os.tmpdir(),'kap-algo63-'))
const binary=path.join(work,process.platform==='win32'?'check.exe':'check')
try{
  for(const [name,options] of [['algo63.cpp',[]],['algo63.cpp',['-DKAP_DISABLE_DOUBLE12']],['reserved5.cpp',[]],['triangle64.cpp',[]],['pentagon64.cpp',[]],['gaps64.cpp',[]],['local_distinct64.cpp',[]],['residual64.cpp',[]],['subgroup64.cpp',[]],['progressions64.cpp',[]]]){
    execFileSync(process.env.CXX||'g++',['-O2','-std=c++17','-I',path.join(__dirname,'../native'),
      ...options,path.join(__dirname,name),'-o',binary],{stdio:'inherit',windowsHide:true})
    if(name==='progressions64.cpp'){
      const input=fs.readFileSync(path.join(__dirname,'../proofs/batch6/checked.txt'))
      execFileSync(binary,[],{input,stdio:['pipe','inherit','inherit'],windowsHide:true})
    }else execFileSync(binary,[],{stdio:'inherit',windowsHide:true})
  }
}finally{
  if(fs.existsSync(binary))fs.unlinkSync(binary)
  fs.rmdirSync(work)
}

// A frozen 3x40 interval has initially untaken columns. Check the
// restored ordinal path, upper boundary and width of every Tail cut.
const assert=require('node:assert/strict')
const {createHash}=require('node:crypto')
const {slice}=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
const {n,m,E,start,end}=require('../lab/live53.json').filter(t=>t.n===3)[4]
const mark=path=>({v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')})
let cursor=mark(start),until=mark(end),cuts=0,calls=0
native.reset()
do{
  const summary={}
  const z=slice(n,m,E,cursor,113,{local:true,until,summary})
  assert(!z.open&&!z.samples.length&&z.done===!z.cursor)
  if(z.stats.byTail){
    cuts+=z.stats.byTail
    assert.equal(summary.maxFull,m)
    assert.equal(summary.wide,false)
  }
  if(z.cursor)assert.notDeepEqual(cursor,z.cursor)
  cursor=z.cursor
  assert(++calls<2000)
}while(cursor)
assert(cuts)
console.log('Full-width Tail cuts on restored 3x40 interval',cuts)

require('./reserved5.cjs')
