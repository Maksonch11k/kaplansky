'use strict'
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict')
const page=fs.readFileSync(require('node:path').resolve(__dirname,'../results65.html'),'utf8')
const doc=Object.fromEntries([...page.matchAll(/\bid="([^"]+)"/g)].map(t=>[t[1],{value:'',innerHTML:''}]))
doc.size.value='0';doc.axis.value='cpu'
const ctx=vm.createContext({document:{getElementById:id=>doc[id]}})
vm.runInContext(page.split('<script>')[1].split('</script>')[0],ctx)
assert.equal(doc.m0.textContent,'95,06 с');assert.equal(doc.m1.textContent,'85,62 с');assert.equal(doc.m2.textContent,'86,87 с')
assert.equal(doc.blocks.innerHTML.split('<tr>').length,5)
for(const rows of [0,6,7,8]){
 doc.size.value=String(rows);doc.size.onchange()
 const n=rows===0?256:rows===8?128:64
 assert.equal(+doc.pos.max,n)
 for(const x of ['cpu','nodes','probes']){
  doc.axis.value=x;doc.axis.onchange()
  for(let i=1;i<=n;i++){
    doc.pos.value=String(i);doc.pos.oninput()
    assert(!/NaN|undefined|Infinity/.test(doc.plot.innerHTML+' '+doc.hits.textContent))
    assert.equal(doc.where.textContent,i+' из '+n)
  }
 }
}
console.log('Interactive report: controls and values verified')
