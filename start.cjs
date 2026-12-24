'use strict'
// Interactive entry point. Read a number as data, never as a shell command.
const os=require('node:os')
async function start(){
  const args=process.argv.slice(2)
  if(!args.includes('--min-workers')&&process.env.KAP_MIN_WORKERS===undefined){
    const max=os.availableParallelism()
    const proposed=String(max)
    let value=proposed
    if(process.stdin.isTTY){
      const input=require('node:readline/promises').createInterface({input:process.stdin,output:process.stdout})
      try{
        for(;;){
          value=(await input.question('Сколько логических ядер выделить на сокращение запретов? От 0 до '+max+', Enter = '+proposed+' > ')).trim()||proposed
          if(/^\d+$/.test(value)&&Number(value)<=max)break
          console.error('Введите целое число в указанном диапазоне.')
        }
      }finally{input.close()}
    }
    process.env.KAP_MIN_WORKERS=value
  }
  // A separate laboratory run never opens a sibling version's database automatically.
  if(process.env.KAP_ISO66!=='0')process.env.KAP_REQUIRE_NATIVE='1'
  process.env.KAP_KNOWLEDGE_RAM??='full'
  process.env.KAP_HISTORY??='1'
  process.env.KAP_REDUCE_DEEP??='1'
  process.env.KAP_CLOSURES65??='1'
  process.env.KAP_MINING65??='2'
  process.env.KAP_JOINT_MS??='30000'
  process.env.KAP_PROJECT65??='0'
  process.env.KAP_GAPS65??='0'
  require('./launch.cjs')
}
start().catch(e=>{console.error(e.message);process.exitCode=1})
