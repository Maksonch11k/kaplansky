'use strict'
const {spawn}=require('node:child_process')
const {randomUUID}=require('node:crypto')
const fs=require('node:fs')
const {templates,validate}=require('./run.cjs')
const {executable}=require('./build.cjs')

// A separate pipe owner survives abrupt server termination long enough
// to reap the solver. No shell, inherited handles or checkpoint files.
if(require.main===module){
  const [n,m,w]=process.argv.slice(2).map(Number)
  if(!templates(n,m)||!Number.isInteger(w)||w<1||w>32)process.exit(2)
  const child=spawn(executable,[w>1?'--parallel':'--full',String(n),String(m),String(w>1?w:0)],
    {cwd:__dirname,windowsHide:true,stdio:['ignore','pipe','ignore']})
  let failed=false
  const stop=()=>{failed=true;child.kill('SIGKILL')}
  process.stdin.on('end',stop).on('error',stop).resume()
  process.on('SIGTERM',stop).on('SIGINT',stop)
  process.stdout.on('error',stop)
  child.once('error',()=>{failed=true})
  child.stdout.on('error',stop).pipe(process.stdout,{end:false})
  child.once('close',(code,signal)=>{
    process.stdin.destroy()
    process.exitCode=!failed&&!signal&&code===0?0:1
  })
}

class CycleRun{
  constructor(limits){
    this.max=Math.min(32,limits.maxWorkers)
    this.sizes=[]
    try{
      fs.accessSync(executable,fs.constants.X_OK)
      for(const n of [3,4])for(let m=n;m<=limits.maxSide&&n*m<=limits.maxCells;m++)
        if(templates(n,m))this.sizes.push([n,m])
    }catch{}
  }
  state(){
    const r=this.run
    return {max:this.max,sizes:this.sizes,run:r?{...r,elapsed:r.result?.elapsed??(performance.now()-this.begin)/1000}:null}
  }
  start(body,bad){
    const {n,m,workers}=body
    if(this.active)bad('Поиск по циклам уже запущен.',409)
    if(!this.sizes.some(([a,b])=>a===n&&b===m||a===m&&b===n)||
       !Number.isSafeInteger(workers)||workers<1||workers>this.max||
       Object.keys(body).some(k=>!['n','m','workers'].includes(k)))bad('Нужны поддерживаемый размер и от 1 до '+this.max+' потоков.')
    const x=Math.min(n,m),y=Math.max(n,m)
    const r=this.run={id:randomUUID(),n,m,workers,phase:'running'}
    this.begin=performance.now()
    const finish=(reason,result)=>{
      const elapsed=(performance.now()-this.begin)/1000
      r.phase='finished'
      r.result={...(reason?{status:'unknown',reason,n:x,m:y}:result),elapsed,requested:{n,m,workers},transposed:n>m}
      this.active=null
    }
    let child
    try{
      child=spawn(process.execPath,[__filename,String(x),String(y),String(workers)],
        {cwd:__dirname,stdio:['pipe','pipe','ignore'],windowsHide:true})
    }catch{return finish('spawn')}
    this.active=child
    this.done=new Promise(resolve=>{
      let reason='',raw=''
      const fail=()=>{reason='process';child.stdin.destroy()}
      child.on('error',fail)
      child.stdin.on('error',fail)
      child.stdout.setEncoding('utf8').on('error',fail).on('data',s=>{
        if(raw.length+s.length>32768)fail()
        else raw+=s
      })
      child.once('close',(code,signal)=>{
        let result
        try{result=JSON.parse(raw)}catch{reason='invalid'}
        if(r.phase==='stopping')reason='cancelled'
        else if(signal||code!==0||!validate(result,x,y,workers))reason=reason||'incomplete'
        finish(reason,result)
        resolve()
      })
    })
  }
  cancel(){
    if(this.active){
      this.run.phase='stopping'
      this.active.stdin.destroy()
    }
    return this.done
  }
}
module.exports={CycleRun}
