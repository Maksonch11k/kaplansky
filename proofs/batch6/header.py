from check import *
def code(E):
 k=0
 seen={}
 for i,(u,v,p,q) in enumerate(E):
    assert i==p and u==0 and 1<=v<=4
    k=k*24+q*4+seen.setdefault(v,len(seen))
 return k
def generate(d,good):
 key=sorted(code(d[i])for i in good)
 assert len(set(key))==len(good)
 S=',\n'.join('    '+','.join(map(str,key[i:i+10]))for i in range(0,len(key),10))
 body='''#pragma once
#include <algorithm>
#include <cstdint>
// F2, torsion-free, exactly six distinct row and ten distinct column labels.
// E stores six quadruples (u,v,p,q) with A[p] B[u] = A[q] B[v].
namespace kap {
struct Triples64 {
  static bool contains(std::uint32_t key) {
    static constexpr std::uint32_t keys[] = {
@@
    };
    return std::binary_search(keys,keys+sizeof(keys)/sizeof(*keys),key);
  }
  static bool excluded(int n,int m,const std::int32_t* E,bool permute=false){
    if(n!=6||m!=10||!E||unsigned(E[0])>=10)return false;
    int target[6],leaf[6],mask=0;
    for(int j=0;j<24;j+=4){
        int p=E[j+2],q=E[j+3];
        if(E[j]!=E[0]||unsigned(E[j+1])>=10||E[j+1]==E[0]||
           unsigned(p)>=6||unsigned(q)>=6||q==p||(mask>>p&1))return false;
        mask|=1<<p;target[p]=q;leaf[p]=E[j+1];
    }
    int rows[6]={0,1,2,3,4,5};
    do {
        int image[6],labels[10]={},k=0;
        for(int i=0;i<6;++i)image[rows[i]]=i;
        std::uint32_t key=0;
        for(int p:rows){
           int &a=labels[leaf[p]];
           if(!a)a=++k;
           if(k>4)return false;
           key=24*key+4*image[target[p]]+(a-1);
        }
        if(contains(key))return true;
    } while(permute&&std::next_permutation(rows,rows+6));
    return false;
  }
};
}
'''.replace('@@',S)
 Path('triples64.hpp').write_text(body)
 Path('checked.txt').write_text(''.join(f'{int(i in good)} '+ ' '.join(map(str,sum(E,[])))+'\n'for i,E in enumerate(d)))
if __name__=='__main__':
 d=json.load(open('stars.json'))
 validate(d)
 generate(d,proof(d,['dup','r2']))

