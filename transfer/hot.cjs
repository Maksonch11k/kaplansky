'use strict'
// One cache per coordinator. The initial selection is the only SQLite
// read. Thereafter observe committed facts, retirements and new scores.
const {system,digest}=require('./verify.cjs')
const reducedSQL='SELECT f.* FROM reduce_short s CROSS JOIN live_facts f ON f.id=s.id WHERE f.kind=0 ORDER BY s.id DESC LIMIT 1024'
const compare=(a,b)=>b.score-a.score||b.id-a.id
function remember(map,key,limit){
  map.set(key,true)
  if(map.size>limit)map.delete(map.keys().next().value)
}
class Hot {
  constructor(db){
    this.best=new Map();this.general=new Map();this.short=new Map();this.latest=new Map()
    this.decoded=new Map()
    const load=(sql,target)=>{
      const rows=db.prepare(sql).all()
      for(const r of rows.reverse()){
        if(r.kind||r.key.length>2048||digest(r.key,r.reason,r.origin)!==r.digest)continue
        if(target===this.best)target.set(r.key,{key:r.key,id:r.id,score:r.score})
        else target.set(r.key,true)
      }
    }
    load('SELECT * FROM live_facts WHERE kind=0 AND score>0 ORDER BY score DESC,id DESC LIMIT 2048',this.best)
    load('SELECT * FROM live_facts WHERE kind=0 AND parents IS NOT NULL ORDER BY id DESC LIMIT 3072',this.general)
    load(reducedSQL,this.short)
    load('SELECT * FROM live_facts ORDER BY id DESC LIMIT 1024',this.latest)
    this.revision=0;this.next=0;this.dirty=true
  }
  add(key,general,short=false){
    if(general)remember(this.general,key,3072)
    if(short)remember(this.short,key,1024)
    remember(this.latest,key,1024)
    this.dirty=true
  }
  hide(key){
    for(const map of [this.best,this.general,this.short,this.latest])
      if(map.delete(key))this.dirty=true
  }
  trim(){
    const ranked=[...this.best.values()].sort(compare)
    for(let i=2048;i<ranked.length;i++)this.best.delete(ranked[i].key)
    return ranked.slice(0,2048)
  }
  credit(key,r){
    if(r.kind||r.covered!=null)return
    if(!this.best.has(key)&&digest(key,r.reason,r.origin)!==r.digest)return
    this.best.set(key,{key,id:r.id,score:r.score})
    if(this.best.size>=4096)this.trim()
    this.dirty=true
  }
  snapshot(last){
    if(this.dirty&&performance.now()>=this.next){
      const keys=[],decoded=new Map()
      let length=0
      const append=key=>{
        if(decoded.has(key))return
        let data=this.decoded.get(key)
        if(data===undefined){
          const t=system(key)
          data=null
          if(t&&t[0]<=3&&t[1].length<=3&&t[1].every(w=>w.length<=(t[0]===2?31:20))){
            const [rank,R]=t
            data=[0,rank,R.length]
            for(const w of R)data.push(w.length,...w)
            data[0]=data.length-1
          }
        }
        // Keep only this selection. Null caches an ineligible exact key.
        decoded.set(key,data)
        if(data){keys.push(key);length+=data.length}
      }
      for(const r of this.trim())append(r.key)
      for(const map of [this.general,this.short,this.latest])
        for(const key of [...map.keys()].reverse())append(key)
      // A score change can reorder the same complete keys. Native
      // registration uses all entries. Keep its IDs stable in this case.
      this.decoded=decoded
      if(!this.current||keys.length!==this.current.keys.length||this.current.keys.some(k=>!decoded.get(k))){
        const words=new Int32Array(new SharedArrayBuffer(4*length))
        let offset=0
        for(const key of keys){
          const row=decoded.get(key)
          words.set(row,offset)
          offset+=row.length
        }
        this.current={id:++this.revision,keys,words}
      }
      this.next=performance.now()+15000;this.dirty=false
    }
    if(this.current.id!==last)return this.current
  }
}
module.exports={Hot,reducedSQL}
