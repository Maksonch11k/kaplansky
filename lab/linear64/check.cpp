#include "linear64.hpp"
#include <cassert>
#include <random>
#include <cstdio>
int main(){
    std::mt19937_64 rnd(471568912);
    for(int count=0;count<200000;++count){
        int n=rnd()%6+1,m=rnd()%6+1,rows=rnd()%21;
        uint64_t U=1ull<<(n+m),a[21],left=(1ull<<n)-1;
        kap::Linear64 z;z.start(n,m);
        for(int i=0;i<rows;++i)z.add(a[i]=rnd()&(U-1));
        bool works=false;
        for(uint64_t v=1;v<U&&!works;++v){
            if(!__builtin_parityll(v&left)||!__builtin_parityll(v&~left))continue;
            int w=0;
            for(int i=0;i<rows&&w<=1;++i)w+=__builtin_parityll(v&a[i]);
            works=w<=1;
        }
        assert(works==z.rejects());
    }
    puts("200000 systems, exhaustive parity oracle OK");
}
