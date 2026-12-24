#pragma once
#include "kap_engine.hpp"
#include "map_state.hpp"
namespace kap {
// At column zero a single alternative partner may improve the entire
// star. Search only possible ends of the words, before building the full
// table. Every successful comparison below checks the actual letters.
struct Star {
    int count=0;
    bool better(int n,int k,const Engine& e,const MapState& state){
        const Word* a=e.rows();
        const Word* b=e.columns();
        if(k<2||b[0].n||a[0].n)return false;
        int head[256],next[128];
        std::fill_n(head,256,-1);
        for(int p=0;p<n;p++){
            auto u=a[p];
            unsigned t=u.n?(unsigned(u[u.n-1])&255):0;
            next[p]=head[t];head[t]=p;
        }
        // X^-1 Y = B[j]. If X is a prefix of Y, then Y ends with
        // B[j]. Otherwise X ends with the inverse first letter of B[j].
        for(int j=1;j<k;j++){
            Word v=b[j];if(!v.n)continue;
            for(int p=head[unsigned(v[v.n-1])&255];p>=0;p=next[p]){
                Word y=a[p];if(y.n<v.n)continue;
                int u=y.n-v.n;
                if(std::memcmp(y.p+u,v.p,v.n*sizeof(int32_t)))continue;
                for(int q=head[u?(unsigned(y[u-1])&255):0];q>=0;q=next[q]){
                    if(a[q].n!=u||(u&&std::memcmp(y.p,a[q].p,u*sizeof(int32_t))))continue;
                    if(state.upgrade(p,q,j))return true;
                }
            }
            for(int q=head[unsigned(-v[0])&255];q>=0;q=next[q]){
                Word x=a[q];if(!x.n||x[x.n-1]!=-v[0])continue;
                int h=1;
                while(h<x.n&&h<v.n&&x[x.n-1-h]==-v[h])++h;
                const int u=x.n-h,t=v.n-h;
                int end=t?v[v.n-1]:u?x[u-1]:0;
                for(int p=head[unsigned(end)&255];p>=0;p=next[p]){
                    Word y=a[p];
                    if(y.n!=u+t||(u&&std::memcmp(y.p,x.p,u*sizeof(int32_t)))||
                       (t&&std::memcmp(y.p+u,v.p+h,t*sizeof(int32_t))))continue;
                    if(state.upgrade(p,q,j))return true;
                }
            }
        }
        return false;
    }
};
}
