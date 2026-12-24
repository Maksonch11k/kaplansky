'use strict'
const {join}=require('node:path')
const {spawnSync}=require('node:child_process')
const profile=join(__dirname,'burst64.cjs')
const workers=Number(process.argv[2]||1)
if(workers!==1&&workers!==2)throw Error('Use 1 or 2 workers')
for(const args of [[join(__dirname,'earlier64.cjs')],...[[0,7291],[1700,7291],[0,512],[200,512]].map(v=>['-r',profile,profile,workers,...v])]){
  const child=spawnSync(process.execPath,['--no-warnings',...args],{env:{...process.env,KAP_REQUIRE_NATIVE:'1',KAP_DISABLE_ARCHIVE:'1'},stdio:'inherit',windowsHide:true})
  if(child.error)throw child.error
  if(child.status!==0)throw Error('Burst check failed')
}
