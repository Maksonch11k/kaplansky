from check import *
def array(a,step=12):
 return ',\n'.join('    '+','.join(map(str,a[i:i+step]))for i in range(0,len(a),step))
def make(d,good,filename='triples64fast.hpp'):
 P=list(itertools.permutations(range(6)))
 F=sorted({tuple(e[3]for e in d[i])for i in good})
 assert len(F)<64
 T=[0]*15625
 C=[0]*(64*(len(F)+1))
 for cid,f in enumerate(F,1):
    for pi,p in enumerate(P):
       g=[0]*6
       for i in range(6):g[p[i]]=p[f[i]]
       key=sum((v-(v>i))*5**i for i,v in enumerate(g))
       assert T[key]>>10 in (0,cid)
       if not T[key]:T[key]=cid*1024+pi
       if tuple(g)!=f:continue
       for i in good:
          E=d[i]
          if tuple(e[3]for e in E)!=f:continue
          labels={}
          key=sum(labels.setdefault(E[v][1],len(labels))*4**j for j,v in enumerate(p))
          C[64*cid+key//64]|=1<<(key%64)
 print(len(F),len(T),len(C))
 H="""#pragma once
#include <cstdint>
// Six equations A[p] B[u] = A[q] B[v] in six quadruples u,v,p,q.
// Canonical under arbitrary permutations of the rows and columns.
namespace kap {
struct Triples64 {
  static bool excluded(int n,int m,const std::int32_t* E,bool=true){
    if(n!=6||m!=10||!E||unsigned(E[0])>=10)return false;
    static constexpr std::uint16_t entry[15625]={
@T@
    };
    static constexpr std::uint32_t permutation[720]={
@P@
    };
    static constexpr std::uint64_t colors[]={
@C@
    };
    static constexpr unsigned power[]={1,5,25,125,625,3125};
    int leaf[6],mask=0;
    unsigned code=0;
    for(int j=0;j<24;j+=4){
        int p=E[j+2],q=E[j+3];
        if(E[j]!=E[0]||unsigned(E[j+1])>=10||E[j+1]==E[0]||
           unsigned(p)>=6||unsigned(q)>=6||q==p||(mask>>p&1))return false;
        mask|=1<<p;leaf[p]=E[j+1];
        code+=power[p]*(q-(q>p));
    }
    unsigned a=entry[code]; if(!a)return false;
    unsigned op=permutation[a&1023],key=0;
    unsigned labels[10]={},k=0;
    for(int i=0;i<6;++i,op>>=3){
        unsigned &v=labels[leaf[op&7]];
        if(!v)v=++k;
        key|=(v-1)<<(2*i);
    }
    if(k>4)return false;
    return (colors[(a>>10)*64+(key>>6)]>>(key&63))&1;
  }
};
}
"""
 Path(filename).write_text(H.replace('@T@',array(T)).replace('@P@',array([sum(v*8**j for j,v in enumerate(p))for p in P])).replace('@C@',array([str(c)+'ULL' if c else '0' for c in C],8)))
if __name__=='__main__':
 d=json.load(open('stars.json'))
 validate(d)
 make(d,proof(d,['dup','r2']))

