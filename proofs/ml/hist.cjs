'use strict'
function compile(data){
 const {types,hist,roots}=data,flags=new Uint8Array(types.length)
 return w=>{
  for(let i=0;i<types.length;i++){
   let x=types[i]
   flags[i]=x[0]*w[0]+x[1]*w[1]+x[2]*w[2]+x[3]*w[3]+x[4]*w[4]>0
  }
  let cost=roots
  entries:for(let item of hist){
   let list=item[0]
   for(let i=0;i<list.length;i++)if(flags[list[i]])continue entries
   cost+=item[1]
  }
  return cost
 }
}
module.exports={compile}
