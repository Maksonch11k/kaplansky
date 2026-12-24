'use strict'
// Small static CommonJS loader restricted to modules physically embedded in this page.
const cache=Object.create(null)
const builtins=Object.create(null)
function use(key){
  if(key.startsWith('node:')) {
    if(key==='node:crypto')return use('offline/crypto.cjs')
    if(!builtins[key])throw Error('Missing built-in '+key)
    return builtins[key]
  }
  if(cache[key])return cache[key].exports
  if(!Object.hasOwn(sources,key))throw Error('Missing module '+key)
  const mod=cache[key]={exports:{}}
  const dir=key.slice(0,key.lastIndexOf('/')+1)
  const req=name=>use(name.startsWith('./')?dir+name.slice(2):name)
  sources[key](req,mod,mod.exports,dir,{env:{}})
  return mod.exports
}
