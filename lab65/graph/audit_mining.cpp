#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <memory>
#include <array>
#include <algorithm>
#include <random>
#include "mining65.hpp"
using namespace kap;
using U=uint64_t;
using P=Mining65::Pair;
using Key=EquationCache::Key;
using T=std::array<int,31>;
static U independent(Word w,int mode){
    int n=w.n;
    int a[31];int best=0;
    for(int i=0;i<n;++i){
        int v=w[i],x=std::abs(v)-1;
        a[i]=2*(x^int(bool(mode&4)))+((v<0)^bool(mode&(1<<x)));
    }
    U ans=UINT64_MAX;
    for(int i=0;i<n;++i){
        U x=1,y=1;
        for(int j=0;j<n;++j){
            x=4*x+a[(i+j)%n];
            y=4*y+(a[(i+n-j)%n]^1);
        }
        ans=std::min({ans,x,y});
    }
    return ans;
}
static U fast(Word w,int mode){
    int t[31];
    for(int i=0;i<w.n;i++){
        int x=w[i],s=x>0?1:-1,k=std::abs(x);
        if(mode&(1<<(k-1)))s=-s;
        t[i]=s*(mode&4?3-k:k);
    }
    return EquationCache::normal({t,w.n});
}
int main(){
    std::mt19937 rng(17313);
    Mining65 mi;mi.mode=2;
    std::array<U,16384> first{};int clashes=0,checked=0;
    for(int it=0;it<20000;it++){
        T A{},B{};
        int n=(it<31?it+1:it%2?31:1+rng()%31),m=it%4?1+rng()%31:31;
        for(T* a:{&A,&B})for(auto &u:*a)u=(1+int(rng()%2))*(rng()%2?1:-1);
        Word a{A.data(),n},b{B.data(),m};
        P best{UINT64_MAX,UINT64_MAX};
        for(int j=0;j<8;++j){
            U x=independent(a,j),y=independent(b,j);
            assert(x==fast(a,j)&&y==fast(b,j));
            P p{std::max(x,y),std::min(x,y)};
            if(p.a<best.a||(p.a==best.a&&p.b<best.b))best=p;
        }
        U u=fast(a,0),v=fast(b,0);
        auto p=mi.signedKey(Mining65::sorted(u,v));assert(p==best);
        auto index=[](U x){return (x*0x9e3779b97f4a7c15ull)>>(64-14);};
        auto &q=first[index(u)];
        if(q&&q!=u){
            ++clashes;auto want=mi.signedKey(Mining65::sorted(q,u));
            if(clashes%100==0)mi.signs.reset();
            assert(want==mi.signedKey(Mining65::sorted(q,u)));
            // Directly compare all eight orbits with the independent encoding.
            int tmp[31],ln=(63-__builtin_clzll(q))/2;U z=q;
            for(int j=ln;j;z>>=2)tmp[--j]=(z&1?-1:1)*(1+int((z>>1)&1));
            P gold{UINT64_MAX,UINT64_MAX};
            for(int j=0;j<8;j++){
                P l=Mining65::sorted(independent({tmp,ln},j),independent(a,j));
                if(l.a<gold.a||(l.a==gold.a&&l.b<gold.b))gold=l;
            }
            assert(want==gold);
        }
        q=u;
        Engine::Basis rel;rel.r=2;rel.words.push_back(a);
        Key k{};assert(EquationCache::extend(k,a)&&EquationCache::extend(k,b));
        mi.start(8);assert(mi.apply(rel,b,&k,[]{return true;}));
        mi.start(6);assert(mi.apply(rel,b,&k,[]{return false;}));
        k.c=1;assert(!mi.apply(rel,b,&k,[]{return false;}));
        k.c=0;rel.k=1;assert(!mi.apply(rel,b,&k,[]{return false;}));
        if((it&1023)==0){
            mi=Mining65{};mi.mode=2;mi.start(6);rel.k=0;
            assert(!mi.apply(rel,b,&k,[]{return false;}));
        }
        ++checked;
    }
    std::printf("cases=%d clashes=%d reset=yes\n",checked,clashes);
}
