#pragma once
#include <algorithm>
#include <cstdint>

namespace kap {
struct Matching63 {
    using Mask=uint32_t;
    static constexpr int limit=32;
    static Mask bit(int i){return Mask(1)<<i;}
    static Mask all(int n){return ~Mask(0)>>(limit-n);}
    static int first(Mask x){
#ifdef __GNUC__
        return __builtin_ctz(x);
#else
        int i=0;while(!(x&1)){x>>=1;++i;}return i;
#endif
    }
    static int count(Mask m){
#if defined(__GNUC__) && defined(__POPCNT__)
        return __builtin_popcount(m);
#else
        m-=(m>>1)&0x55555555u;
        m=(m&0x33333333u)+((m>>2)&0x33333333u);
        return int((((m+(m>>4))&0x0f0f0f0fu)*0x01010101u)>>24);
#endif
    }
    Mask adj[limit]{};
    void add(Mask ends){
        int a=first(ends),b=first(ends^bit(a));
        adj[a]|=bit(b);adj[b]|=bit(a);
    }
    // Maximum possible number covered, allowing any edges incident
    // with a deleted vertex (each such edge covers at most two).
    int capacity(Mask left)const{
        int total=0;
        while(left){
            Mask color[2]={bit(first(left)),0};
            Mask todo=color[0];left^=todo;
            bool bipartite=true;
            while(todo){
                int i=first(todo);todo^=bit(i);
                int s=(color[1]>>i)&1;
                if(adj[i]&color[s])bipartite=false;
                Mask more=adj[i]&left;
                color[1-s]|=more;todo|=more;left^=more;
            }
            int a=count(color[0]),b=count(color[1]);
            total+=bipartite?2*std::min(a,b):((a+b)&~1);
        }
        return total;
    }
    bool shortfall(Mask left,int need)const{
        if(capacity(left)<need)return true;
        if(need<=2)return false;
        int pivot=-1,high=2;
        for(Mask x=left;x;x&=x-1){
            int i=first(x),degree=count(adj[i]&left);
            if(degree>high){high=degree;pivot=i;}
        }
        return pivot>=0&&2+capacity(left^bit(pivot))<need;
    }
    bool augment(int i,Mask& visited,int *match)const{
        Mask next=adj[i]&~visited;
        while(next){
            int j=first(next);
            visited|=bit(j);
            if(match[j]<0||augment(match[j],visited,match)){
                match[j]=i;return true;
            }
            next&=~visited;
        }
        return false;
    }
    bool perfect(int size)const{
        int match[limit];std::fill_n(match,size,-1);
        for(int i=0;i<size;i++){
            Mask visited=0;
            if(!augment(i,visited,match))return false;
        }
        return true;
    }
};
}
