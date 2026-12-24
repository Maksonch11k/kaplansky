'use strict'
const {prove}=require('./external.cjs')
const {enumerate}=require('./arbitrary12.cjs')
const max=9
const total={pairs:0,forms:0,calls:0,go:0}
function weight(x){return x.toString(2).replaceAll('0','').length}
for(let p=1;p<2<<max;p+=2)for(let q=1;q<=p;q+=2){
  if(p===q||weight(p)+weight(q)!==6)continue
  const cases=[...enumerate(p,q)]
  total.pairs++
  total.forms+=cases.length
  try{
    const r=prove(cases)
    total.calls+=r.calls;total.go+=r.go
  }catch(e){console.log({p,q});throw e}
}
console.log(total)
