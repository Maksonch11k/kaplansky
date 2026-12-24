#pragma once
#include <cstdint>
// For a,b distinct sums of disjoint nonempty sets of coordinates, solve
// a.x=b.x=1, with at most one nonzero entry in Mx. Each offered row is
// the coefficient mask of a certified class of group elements.
namespace kap {
class Linear64 {
    using U=uint64_t;
    U rows[64]{},proof[64],dependent=0,target=0;
    U reduce(U& v)const{
        U path=0;
        while(v){
            int p=__builtin_ctzll(v);
            if(!rows[p])break;
            v^=rows[p];path^=proof[p];
        }
        return path;
    }
  public:
    void add(U v,bool removable=true){
        U path=reduce(v);
        if(!v){dependent|=path;return;}
        int p=__builtin_ctzll(v);
        rows[p]=v;
        proof[p]=path|(U(removable)<<p);
    }
    void start(int n,int m){
        target=(U(1)<<n)-1;
        add(target|(((U(1)<<m)-1)<<n),false);
    }
    bool rejects()const{
        U a=target,p=reduce(a);
        return a||(p&~dependent);
    }
};
}

