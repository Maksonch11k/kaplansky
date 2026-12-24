// Verify the packing bound against independently constructed partial
// matchings, using an adversarial oracle accepting just their equations.
// These are tests of the implication, not proposed zero divisors.
#include "residual.hpp"
#include <iostream>
#include <random>
#include <cassert>
#include <set>
#include <numeric>
using V=std::vector<int32_t>;
using List=std::vector<V>;
using namespace kap;
static void append(V& x,int a){
    if(!x.empty()&&x.back()==-a)x.pop_back();
    else x.push_back(a);
}
static V prod(V x,const V& y){
    for(auto a:y)append(x,a);
    return x;
}
static V inv(V v){
    std::reverse(v.begin(),v.end());
    for(auto& x:v)x=-x;
    return v;
}
static Word span(const V& x){return {x.data(),int(x.size())};}
static V root(V x){
    while(x.size()>1&&x.front()==-x.back()){x.pop_back();x.erase(x.begin());}
    for(size_t p=1;p<x.size();p++)if(x.size()%p==0&&
        std::equal(x.begin(),x.end()-p,x.begin()+p)){x.resize(p);break;}
    return x;
}
static std::mt19937 rng(17023);
static V letters(int k,int rank=3){
    V x;
    while(int(x.size())<k){
        const int sign=rng()%2?1:-1;
        const int digit=int(1+rng()%rank);
        append(x,sign*digit);
    }
    return x;
}
struct Pair{int i,j,p,q;};
static int positive=0,negative=0,shared=0,direct=0,checked=0;
static void sample(int n,int m,int active){
    MapState state(n,m);
    // Random perfect matching of the used products, reserving room
    // for uncovered products with partners in the anonymous columns.
    state.rank=100000;
    V cells(n*active),free(n*(m-active));std::iota(cells.begin(),cells.end(),0);
    std::iota(free.begin(),free.end(),n*active);
    std::shuffle(cells.begin(),cells.end(),rng);
    std::shuffle(free.begin(),free.end(),rng);
    int left=12+(n*active)%2;
    int depth=(int(cells.size())-left)/2;
    if(depth<=n)return;
    std::vector<Pair> edges;
    const int external=std::min<int>(left,free.size())-2*int(rng()%2);
    int need=external-((external^left)&1);
    while(!cells.empty()){
        int x=cells.back();cells.pop_back();
        V& other=int(cells.size())<need?free:cells;
        auto y=std::find_if(other.begin(),other.end(),[&](int v){
            return x%n!=v%n&&x/n!=v/n&&state.fits(x/n,v/n,x%n,v%n);
        });
        if(y==other.end())return;
        Pair e={x/n,*y/n,x%n,*y%n};
        other.erase(y);edges.push_back(e);
        state.add(e.i,e.j,e.p,e.q);
    }
    for(int j=int(edges.size());j-->depth;){auto e=edges[j];state.remove(e.i,e.j,e.p,e.q);}
    V before=state.target,degree=state.degree;
    List coords={{},{1},{2},{3}};
    while(int(coords.size())<n)coords.push_back(letters(4));
    for(int j=0;j<active;j++)coords.push_back(letters(10));
    coords.push_back(letters(8));coords.push_back(letters(7));
    Engine::Basis b;b.n=n;b.k=active;b.r=3;
    for(const V& w:coords)b.words.push_back(span(w));
    auto value=[&](Pair e){return prod(coords[e.p],coords[n+e.i]);};
    std::set<V> allow;
    auto allowBoth=[&](V x,V y,V s,V r){
        allow.insert(root(prod(prod(prod(x,inv(y)),r),inv(s))));
        allow.insert(root(prod(prod(prod(y,inv(x)),s),inv(r))));
    };
    for(int j=depth;j<int(edges.size());j++){
        auto u=edges[j];
        if(u.j<active){
            ++direct;allowBoth(value(u),prod(coords[u.q],coords[n+u.j]),{},{});
        }else for(int i=depth;i<j;i++)if(edges[i].j==u.j){
            ++shared;auto v=edges[i];
            allowBoth(value(u),value(v),coords[u.q],coords[v.q]);
        }
    }
    auto check=[&](bool adversary){
        ForcedColumns f;
        bool ans=f.reject(b,n,m,active,depth,0,state,1000,[&](const auto&,Word w){
            ++checked;
            return !adversary||!allow.count(V(w.begin(),w.end()));
        });
        assert(f.checked==1);
        assert(state.target==before&&state.degree==degree);
        if(adversary){assert(!ans);++negative;}
        else if(ans)++positive;
    };
    check(true);check(false);
    // All removed pairs must still be legal, including pairs sharing
    // one and the same new column.
    for(int j=depth;j<int(edges.size());j++){
        auto e=edges[j];assert(state.fits(e.i,e.j,e.p,e.q));state.add(e.i,e.j,e.p,e.q);
    }
}
int main(){
    for(int j=0;j<6500;j++){
        int n=4+rng()%7,m=n+1+rng()%4;
        if(n*m%2)m++;
        int a=m-1-rng()%std::min(m-3,3);
        sample(n,m,a);
    }
    assert(positive>800&&negative>800&&direct>500&&shared>500);
    std::cout<<"Feasible "<<negative<<", contradictions "<<positive<<", direct "<<direct
             <<", same new column "<<shared<<", calls "<<checked<<"\n";
    // Imposed consequences must not rule out a free rank-two image with
    // marked elements 1,x,y,w(x,y). Include different primitive powers.
    Engine e;int tested=0;
    for(int i=0;i<2000;i++){
        V h=letters(4+rng()%6,2),z=letters(2+rng()%7,2);
        V def=prod({-3},h),eq=prod(prod(def,z),prod(inv(def),inv(z)));
        V u=letters(4,2);
        V rel=root(prod(prod(prod(def,u),def),inv(u)));
        if(rel.empty())continue;
        Engine::Basis b;b.n=4;b.k=1;b.r=3;
        b.words.resize(5);
        b.words.push_back(span(def));b.words.push_back(span(eq));
        if(i%2==0)rel=root(prod(rel,rel));
        int code=e.impose(b,span(rel));
        assert(code==0||code==3);
        if(code==3)assert(e.certificate(true)==0);
        ++tested;
    }
    std::cout<<"Free images "<<tested<<"\n";assert(tested>1800);
}
