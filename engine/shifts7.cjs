'use strict'
// A matched pair gives A[r]^-1 A[s] = B[i] B[j]^-1.
// Store one symbol per UNORDERED pair per axis. The sign of a link
// records inversion. No path compression: a stack pop undoes one union.
const id=(a,b)=>a<b?b*(b-1)/2+a:a*(a-1)/2+b
class Shifts {
  constructor(n,m,cap=Infinity){
    this.cap=cap
    this.rows=n
    this.split=n*(n-1)/2
    const length=this.split+m*(m-1)/2
    this.parent=new Int32Array(length)
    this.next=new Uint32Array(length)
    this.weight=new Uint32Array(length)
    this.merged=new Uint32Array(n*m/2)
    this.from=new Int32Array(n+m)
    this.to=new Int32Array(n+m)
    this.labels=new Int32Array(n+m)
  }
  representative(v){
    let sign=1
    while(this.parent[v]){
      const p=this.parent[v]
      if(p<0)sign=-sign
      v=Math.abs(p)-1
    }
    return sign*(v+1)
  }
  splice(a,b){
    const t=this.next[a]||a+1
    this.next[a]=this.next[b]||b+1
    this.next[b]=t
  }
  check(root){
    // Within each class every directed arrow has the same shift.
    // It must give disjoint directed paths on each side. The two
    // vertex alphabets are disjoint, so one pass handles both axes.
    const {from,to,labels}=this
    from.fill(-1);to.fill(-1)
    let w=root,count=0,rowCount=0
    do{
      const col=w>=this.split
      if(!col&&++rowCount>this.cap)return false
      const x=col?w-this.split:w
      const hi=Math.floor((1+Math.sqrt(1+8*x))/2)
      const off=col?this.rows:0
      let u=off+x-hi*(hi-1)/2,v=off+hi
      if(this.representative(w)<0){const t=u;u=v;v=t}
      if(from[u]>=0||to[v]>=0)return false
      from[u]=v;to[v]=u;labels[count++]=u
      w=this.next[w]-1
    }while(w!==root)
    let remaining=count
    for(let i=0;i<count;i++){
      const u=labels[i]
      if(to[u]<0)for(let t=u;from[t]>=0;t=from[t])remaining--
    }
    return remaining===0
  }
  // For a known column ratio, all row arrows in its signed class
  // imply equal products. If both products were left unmatched when
  // the later column was sealed, this is not the greedy representative.
  odd(i,j,mate){
    const n=this.rows,key=this.split+id(i,j),sign=this.representative(key)<0
    if(!this.next[key])return false
    const a=i*n,b=j*n,last=(j+1)*n
    for(let w=this.next[key]-1;w!==key;w=this.next[w]-1){
      if(w>=this.split)continue
      const hi=Math.floor((1+Math.sqrt(1+8*w))/2)
      const lo=w-hi*(hi-1)/2
      const rev=(this.representative(w)<0)!==sign
      const x=mate[a+(rev?hi:lo)],y=mate[b+(rev?lo:hi)]
      if((x<0||x>=last)&&(y<0||y>=last))return true
    }
    return false
  }
  add(k,i,j,r,s){
    const x=this.representative(id(r,s))*(r<s?1:-1)
    const y=this.representative(this.split+id(i,j))*(i<j?1:-1)
    let a=Math.abs(x)-1,b=Math.abs(y)-1
    this.merged[k]=0
    if(a===b)return x===y // a nonidentity element cannot equal its inverse
    if(this.weight[a]<this.weight[b]){const t=a;a=b;b=t}
    this.merged[k]=b+1
    this.parent[b]=(x<0)===(y<0)?a+1:-(a+1)
    this.weight[a]+=this.weight[b]+1
    this.splice(a,b)
    return this.weight[a]===1||this.check(a)
  }
  undo(k){
    const b=this.merged[k]-1
    if(b<0)return
    const a=Math.abs(this.parent[b])-1
    this.weight[a]-=this.weight[b]+1
    this.splice(a,b)
    this.parent[b]=0
  }
}
module.exports={Shifts}
