'use strict'
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {spawnSync}=require('node:child_process')
process.chdir(__dirname)
const [name,n='1',...requested]=process.argv.slice(2)
assert(/^[a-zA-Z0-9_-]+$/.test(name)&&Number.isSafeInteger(+n)&&+n>=1&&+n<=100)
const folder=path.join(__dirname,'results',name)
fs.mkdirSync(path.dirname(folder),{recursive:true})
fs.mkdirSync(folder)
fs.mkdirSync('tmp',{recursive:true})
const env={...process.env,KAP_REQUIRE_NATIVE:'1',KAP_ENUMERATE:'1',KAP_JOINT:process.env.SUITE==='stars'?'1':'0',KAP_DISABLE_ARCHIVE:'0',NODE_NO_WARNINGS:'1'}
const args=requested.length?requested:['vA-online','vB-online','vA-frozen','vA-off']
assert(args.every(x=>/^(v[AB]|project|joint|vA30|joint30)-(online|off|frozen)$/.test(x))&&new Set(args).size===args.length)
function command(label,program,argv){
 const out=fs.openSync(path.join(folder,label+'.log'),'wx'),err=fs.openSync(path.join(folder,label+'.err'),'wx')
 try{
  const result=spawnSync(program,argv,{env,stdio:['ignore',out,err],windowsHide:true})
  if(result.status!==0)throw Error('failure '+label+' '+(result.error||result.signal||result.status)+'; inspect '+folder+'/'+label+'.err')
 }finally{fs.closeSync(out);fs.closeSync(err)}
}
command('validation',process.execPath,['suite.cjs'])
const logs=[]
for(let i=0;i<+n;i++)for(const variant of (i%2?[...args].reverse():args)){
 const label=String(i).padStart(3,'0')+'-'+variant
 console.error(new Date().toISOString(),label)
 command(label,'bash',['launch.sh',...variant.split('-')])
 logs.push(path.join(folder,label+'.log'))
}
command('report','python3',['report.py',...logs])
process.stdout.write(fs.readFileSync(path.join(folder,'report.log')))
