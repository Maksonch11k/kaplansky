'use strict'
// Export actual positions without opening the live queue for writing.
const {DatabaseSync}=require('node:sqlite'),{createHash}=require('node:crypto'),assert=require('node:assert/strict')
const path=require('node:path')
const old=path.resolve(__dirname,'../../../turbo67/Turbo67')
const db=new DatabaseSync('file:'+path.resolve(process.argv[2]||old+'/state/last.sqlite')+'?immutable=1',{readOnly:true})
const r=db.prepare("select rec,digest from runs").all().map(row=>{
 assert.equal(createHash('sha256').update(row.rec).digest('hex'),row.digest);return JSON.parse(row.rec)
}).find(x=>x.version==='dbcfd135418b3d24a80cc86698380327a854c2ce617894fc6d2d491340181db4'&&x.n===10&&x.m===10)
assert(r)
db.close()
const d=require(old+'/engine/dense67.cjs')
const out=[]
for(const t of r.tasks)for(const p of t.parts){
 if(!p.cursor)continue
 const z=d.slice(t.edges,p.cursor,1024,{parallel:true,until:p.until})
 const E=z.preview.filter(a=>a[0]<5&&a[1]<5)
 out.push({root:t.edges,start:p.cursor,until:p.until,E})
}
console.log(JSON.stringify(out))
