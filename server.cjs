'use strict'
const {backend}=require('./engine/turbo.cjs')
const http=require('node:http')
const fs=require('node:fs')
const path=require('node:path')
const {randomBytes}=require('node:crypto')
const {Store,version}=require('./store.cjs')
const {Jobs,webEstimate,bad,swap,limits}=require('./jobs.cjs')
const {once}=require('node:events')

const treeOnly=process.env.KAP_TREE7==='1'
const defaultPort=treeOnly?8903:8902
async function createApp({port=defaultPort,minWorkers=0,folder=path.join(__dirname,'state',treeOnly?'tree7':''),copyTo,ms,history=true}={}){
  const cycles=new (require('./cycles/web.cjs').CycleRun)({...limits,maxSide:512,maxCells:16384})
  const token=randomBytes(32).toString('hex')
  const staticFiles=new Map([
    ['/', ['index.html','text/html']],['/app.js',['app.js','application/javascript']],
    ['/style.css',['style.css','text/css']]
  ])
  const server=http.createServer({requestTimeout:10000,headersTimeout:10000},(req,res)=>{
    res.setHeader('Cache-Control','no-store')
    res.setHeader('X-Content-Type-Options','nosniff')
    res.setHeader('X-Frame-Options','DENY')
    res.setHeader('Content-Security-Policy',"default-src 'self'; img-src 'self' data:; style-src 'self' 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'; object-src 'none'")
    res.setHeader('Referrer-Policy','no-referrer')
    function json(body,status=200){
      res.writeHead(status,{'Content-Type':'application/json; charset=utf-8'})
      res.end(JSON.stringify(body))
    }
    async function route(){
      const host=req.headers.host
      if(!['127.0.0.1:'+port,'localhost:'+port].includes(host))bad('Нужен локальный адрес.',403)
      if(req.headers.origin&&req.headers.origin!=='http://'+host)bad('Другой источник запроса.',403)
      const u=new URL(req.url,'http://'+host)
      const p=u.pathname,q=u.searchParams
      const state=id=>({...jobs.state(id),cycles:cycles.state(),token,backend,links71:process.env.KAP_TREE7!=='0',denseLearning:process.env.KAP_DENSE_LEARN!=='0'&&require('./engine/backend.cjs').native?.denseTraining67===1,dense67:require('./engine/turbo.cjs').denseEnabled,iso66:require('./engine/turbo.cjs').isoEnabled,engine:version.slice(0,12),seed:store.seed,size:store.bank.info().systems||store.memo.size})
      if(req.method==='GET'){
        if(staticFiles.has(p)){
          const [name,type]=staticFiles.get(p)
          const data=await fs.promises.readFile(path.join(__dirname,'static',name))
          res.writeHead(200,{'Content-Type':type+'; charset=utf-8'});res.end(data);return
        }
        if(p==='/favicon.ico'){res.writeHead(204);res.end();return}
        if(p==='/api/cycles.json'){
          const r=cycles.run
          if(!r?.result||r.id!==q.get('id'))bad('Нет результата поиска по циклам.',404)
          res.setHeader('Content-Disposition','attachment; filename="cycles-'+r.n+'x'+r.m+'.json"')
          return json(r.result)
        }
        if(p==='/api/experience'){
          res.setHeader('Content-Disposition','attachment; filename="kaplansky-turbo67-report.json"')
          return json({version,at:new Date().toISOString(),reduction:jobs.reduction?.info(),bank:store.bank.info(),top:store.bank.leaders(),
            runs:[...jobs.runs.values()].map(r=>({n:r.n,m:r.m,status:r.status,tests:r.tests,
              done:r.done,total:r.total,elapsed:jobs.elapsed(r),stats:r.stats,experience:r.experience}))})
        }
        if(p==='/api/state')return json(state(q.get('id')))
        if(p==='/api/estimate')return json(await webEstimate(Number(q.get('n')),Number(q.get('m'))))
        if(p==='/api/export'){
          const r=jobs.runs.get(q.get('id'))
          if(!r)bad('Запуск не найден.',404)
          const run=jobs.view(r,true)
          res.writeHead(200,{'Content-Type':'application/json; charset=utf-8',
            'Content-Disposition':'attachment; filename="kaplansky-'+r.n+'x'+r.m+'.json"'})
          res.write(JSON.stringify({version:r.version,run,format:'[column1,column2,row1,row2], zero-based'}).slice(0,-1)+',"candidates":[')
          let count=0
          for(const E of store.candidates(run.id,run.open)){
            if(res.destroyed)return
            const s=(count++?',':'')+JSON.stringify(swap(E,run.transposed))
            if(!res.write(s))await new Promise(resolve=>{
              const ready=()=>{res.off('close',ready);res.off('drain',ready);resolve()}
              res.once('drain',ready);res.once('close',ready)
            })
          }
          if(count!==run.open)throw Error('Неполная выгрузка')
          res.end(']}')
          return
        }
      }
      if(req.method==='POST'&&['/api/start','/api/pause','/api/resume','/api/stop','/api/reduce','/api/cycles','/api/cycles-cancel'].includes(p)){
        if(req.headers['x-run-token']!==token)bad('Обновите страницу для управления запуском.',403)
        if(req.headers['content-type']?.split(';')[0]!=='application/json')bad('Требуется JSON.',415)
        let s=''
        for await(const part of req){s+=part;if(s.length>4096)bad('Слишком большой запрос.',413)}
        let body
        try{body=JSON.parse(s)}catch{bad('Ошибка JSON.')}
        if(!body||typeof body!=='object'||Array.isArray(body))bad('Неверные параметры.')
        if(p==='/api/cycles'||p==='/api/cycles-cancel'){
          if(p==='/api/cycles'){
            if(closing||jobs.failed||jobs.closing)bad('Сервер остановлен.',503)
            if(jobs.active)bad('Сначала поставьте текущий запуск на паузу.',409)
            cycles.start(body,bad)
          }else{
            if(!cycles.active||cycles.run.id!==body.id)bad('Этот поиск уже не выполняется.',409)
            cycles.cancel()
          }
          return json(cycles.state())
        }
        if(cycles.active&&(p==='/api/start'||p==='/api/resume'))bad('Дождитесь окончания поиска по циклам или отмените его.',409)
        const result=p==='/api/start'?jobs.start(body):jobs.command(p.slice(5),body)
        return json({...state(result.id),reused:result.reused})
      }
      bad('Страница не найдена.',404)
    }
    route().catch(e=>{
      if(!e.httpCode)console.error(e)
      if(res.headersSent)res.destroy()
      else json({error:e.httpCode?e.message:'Сбой сервера. '+e.message},e.httpCode||500)
    })
  })
  server.listen(port,'127.0.0.1')
  await once(server,'listening')
  port=server.address().port
  let store,jobs
  try{
    store=new Store(folder,copyTo,{history})
    jobs=new Jobs(store,{ms,minWorkers})
  }catch(e){server.close();if(store)await store.close();throw e}
  server.once('close',()=>cycles.cancel())
  const tick=setInterval(()=>store.snapshot(),45000)
  tick.unref()
  let closing
  function close(){
    if(closing)return closing
    closing=(async()=>{
      clearInterval(tick)
      server.close()
      server.closeAllConnections()
      await Promise.all([cycles.cancel(),jobs.close()])
    })()
    return closing
  }
  return {server,jobs,store,port,close}
}
if(require.main===module){
  const args=process.argv.slice(2)
  function opt(k){
    const j=args.indexOf('--'+k)
    return j<0?undefined:args[j+1]
  }
  const port=Number(opt('port')??defaultPort)
  const minWorkers=opt('min-workers')??process.env.KAP_MIN_WORKERS??0
  createApp({port,minWorkers,folder:opt('state'),copyTo:opt('backup'),history:process.env.KAP_HISTORY!=='0'}).then(app=>{
    console.log('Kaplansky Turbo 7.4.0 ['+backend+']  http://127.0.0.1:'+app.port+'/   '+app.store.bank.info().systems+' verified systems. Minimizers: '+minWorkers)
    for(const sig of ['SIGINT','SIGTERM','SIGBREAK'])process.on(sig,()=>app.close().then(()=>process.exit(0)))
  }).catch(e=>{console.error(e);process.exitCode=e.code==='EADDRINUSE'?98:1})
}
module.exports={createApp}
