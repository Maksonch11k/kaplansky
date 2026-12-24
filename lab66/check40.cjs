'use strict'
const assert=require('node:assert/strict')
// Colour refinement separates the non-isomorphic children. An explicit
// relabelling witnesses every pair not separated by refinement.
module.exports=function check40(base,kids,survivors){
function graph(E){
 let adj=Array.from({length:80},()=>[]), col=adj.map((_,i)=>+(i>=40))
 function cell(r,c){const x=adj.length;adj.push([r,c+40]);adj[r].push(x);adj[c+40].push(x);col.push(2);return x}
 for(const [a,b,r,s] of E){
  const u=cell(r,a),v=cell(s,b);adj[u].push(v);adj[v].push(u);
 }
 return {adj,col}
}
const graphs=kids.map(([c,r])=>graph([...base,[1,c,0,r]]))
let classes=3;
for(let k=0;k<200;k++){
 const map=new Map();
 for(const g of graphs){
  g.col=g.adj.map((nb,i)=>{
   const key=g.col[i]+':'+nb.map(j=>g.col[j]).sort((a,b)=>a-b).join(',');
   if(!map.has(key))map.set(key,map.size);return map.get(key)
  })
 }
 const counts = new Map()
 for(let i=0;i<graphs.length;i++){
   const h=[...graphs[i].col].sort((a,b)=>a-b).join(',');
   const a=counts.get(h)||[];a.push(kids[i]);counts.set(h,a)
 }

 if(classes===map.size){
    const swp=(k,a,b)=>k===a?b:k===b?a:k
    const row=i=>swp(swp(i,2,3),38,39),col=j=>swp(j,3,4)
    function canon(E){return E.map(([i,j,p,q])=>[col(i),col(j),row(p),row(q)]).sort((a,b)=>a[2]-b[2]||a[0]-b[0])}
    assert.deepEqual(canon(base),base)
    for(const group of counts.values()){
      if(group.length>1){assert.equal(group.length,2);const [[c,r],[d,s]]=group;assert.deepEqual(canon([[1,c,0,r]]),[[1,d,0,s]])}
    }
    assert.equal(counts.size,13)
    for(const group of counts.values())
      assert.equal(group.filter(([i,j])=>survivors.some(([a,b])=>i===a&&j===b)).length,1)
    return;
 }
 classes=map.size
}
throw Error('refinement failed')
}
