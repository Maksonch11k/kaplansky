'use strict'
// The historical fixtures assume star IDs, or the 425 designated dense
// roots. Run them in their own process without changing desktop defaults.
const {execFileSync}=require('node:child_process')
execFileSync(process.execPath,[process.env.npm_execpath,'run','test:legacy'],{
  cwd:require('node:path').resolve(__dirname,'..'),windowsHide:true,stdio:'inherit',
  env:{...process.env,KAP_TREE7:'0'}
})
