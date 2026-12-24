#include "charts.hpp"
#include "normal.hpp"
#include "star.hpp"
#include "polynomial.hpp"
#include <cassert>
#include <random>
#include <iostream>
using namespace kap;
using V=std::vector<int32_t>;
static Word span(const V& w){return {w.data(),int(w.size())};}
static std::mt19937 gen(78101);
static void put(V &w,int x){
    if(w.empty()||x!=-w.back())w.push_back(x);
    else w.pop_back();
}
static V inverse(const V& w){
    V u;
    for(auto i=w.rbegin();i!=w.rend();i++)u.push_back(-*i);
    return u;
}
static void checkCharts(){
    Charts charts;
    const V images[6][2]={{{1},{2}},{{-1},{2}},{{1,2},{2}},{{1,-2},{2}},{{1},{2,1}},{{1},{2,-1}}};
    for(int i=0;i<20000;i++){
        V w;
        const int n=1+gen()%31;
        for(int j=0;j<n;j++)put(w,(gen()%2?1:-1)*int(1+gen()%2));
        if(w.empty())continue;
        Word a=Engine::root(span(w));
        auto t=charts.lookup(a);
        for(int k=0;k<6;k++){
            V r;
            for(int x:a){
                auto v=images[k][std::abs(x)-1];
                for(int y:(x>0?v:inverse(v)))put(r,y);
            }
            assert(t.id[k]==Coverage::label(Engine::root(span(r))));
        }
    }
}
static void checkStars(){
    int tested=0,wins=0;
    for(int n=4;n<=26;n++)for(int rep=0;rep<300;rep++){
        int m=n+rep%3;
        MapState a(n,m);
        V dest(n),column(n);
        auto used=[&](int j,int q){return a.target[n*j+q]>=0;};
        for(int p=0;p<n;p++){
            int j,q;
            do{j=1+gen()%(m-1);q=gen()%n;}while(q==p||used(j,q));
            a.add(0,j,p,q);dest[p]=q;column[p]=j;
        }
        a.seal();
        for(int p=0;p<n;p++){
            int q=gen()%n,j=1+gen()%(m-1);
            if(p==q||dest[p]==q||column[p]==j||used(j,q))continue;
            MapState b(n,m);V freq(n);
            for(int i=0;i<n;i++){
                b.add(0,i==p?j:column[i],i,i==p?q:dest[i]);
                ++freq[i==p?q:dest[i]];
            }
            int dup=0,mutual=0;
            for(int i=0;i<n;i++){
                dup+=std::max(0,freq[i]-1);
                mutual+=b.target[b.target[i]]==i;
            }
            bool eligible=(n&1)?(3*n<=2*m||dup>1):(dup>0||mutual<n);
            const bool better=b.score(0)>a.rank&&eligible;
            assert(a.upgrade(p,q,j)==better);
            ++tested;wins+=better;
        }
    }
    assert(wins>1000);
    std::cout<<tested<<" star score comparisons, "<<wins<<" strict improvements\n";
}
static void checkPowers(){
    Polynomial p;
    for(int scale:{1,2,-1,-3})for(bool dual:{false,true})for(int other=0;other<4;other++){
        V rows[4];Word a[4];int k=0;
        for(int j=0;j<4;j++){
            auto &u=rows[j];u={4};
            if(j==other)u.push_back(5);
            else{
                int h=(k==2?3:k)*scale;
                ++k;
                put(u,3);
                for(int i=0;i<std::abs(h);i++){
                   put(u,h>0?1:-2);put(u,h>0?2:-1);
                }
                put(u,-3);
            }
            if(dual)u=inverse(u);
            a[j]=span(u);
        }
        assert(p.check(a,4,15,dual));
        assert(!p.check(a,4,16,dual));
    }
    V t[4]={{1},{2},{3},{4}};Word a[4];
    for(int i=0;i<4;i++)a[i]=span(t[i]);
    assert(!p.check(a,4,15));
    int q[]={0,1,3,7,15,31};
    assert(Polynomial::sparse(q,6,31,10));
}
static void checkNormal(){
    V w1={-2,-1,-2,1},w2={3,-1,-3,1},w3={-2,3,-1,2,-3,1};
    Engine e;e.rank=3;
    e.R={span(w1),span(w2)};
    assert(!Normal::reject(e));
    e.R.push_back(span(w3));assert(Normal::reject(e));
    e.rank=4;assert(!Normal::reject(e));
    V a={91,75},b={-91,74},c={91,91};
    e.rank=103;e.R={span(a),span(b)};
#if defined(__SIZEOF_INT128__)
    assert(e.noWideMarker());
#endif
    e.R.push_back(span(c));assert(!e.noWideMarker());
}
int main(){
    checkPowers();checkNormal();checkCharts();checkStars();
    std::cout<<"Polynomial, signed conjugation and six bases OK\n";
}
