#include "coverage.hpp"
#include <cassert>
#include <random>
#include <numeric>
#include <iostream>
using namespace kap;
using V=std::vector<int32_t>;
static Word span(const V& w){return {w.data(),int(w.size())};}
static V rev(V w){
    std::reverse(w.begin(),w.end());
    for(int& x:w)x=-x;
    return w;
}
static void mul(V& w,const V& u){
    for(int x:u){
        if(!w.empty()&&w.back()==-x)w.pop_back();
        else w.push_back(x);
    }
}
static V cyclic(V w){
    while(w.size()>1&&w.front()==-w.back()){
        w.erase(w.begin());w.pop_back();
    }
    return w;
}
static std::mt19937 rnd(48295);
static V letters(int n){
    V w;
    while(int(w.size())<n){
        int x=1+rnd()%2;
        if(rnd()%2)x=-x;
        if(w.empty()||x!=-w.back())w.push_back(x);
    }
    return w;
}
static int checked=0;
static void symbols(){
    // Enumerate the alternating alphabet independently from the digit trie.
    // The full group proof never assumes distinct auxiliary path columns.
    Engine e;
    V v;
    int good=0,bad=0;
    auto build=[&](auto&& self,int n)->void{
        if(int(v.size())<n){
            for(int q=0;q<3;q++)if(v.empty()||v.back()!=q){
                v.push_back(q);self(self,n);v.pop_back();
            }
            return;
        }
        if(v.back()==v.front())return;
        V w;
        for(int j=0;j<n;j++)if(v[j])w.push_back(j%2?v[j]:-v[j]);
        int id=Coverage::label(span(w));
        assert(id!=1&&id>=0&&id<relation_data::count);
        if(id)++good;else ++bad;
        V u=rev(w);
        assert(Coverage::label(span(u))==id);
        std::rotate(u.begin(),u.begin()+1,u.end());
        assert(Coverage::label(span(u))==id);
        Word a=span(v);
        int r=e.classifyBouquet(3,&a,1,false);
        if(r==3)r=e.certificate();
        assert(r>=0);
        if(r>0)assert(!id);
        ++checked;
    };
    for(int n=4;n<=relation_data::cost;n+=2)build(build,n);
    int64_t entries=0;
    for(int i=1;i<relation_data::count;i++){
        assert(Coverage::possible(i,i));
        for(int j=1;j<relation_data::count;j++){
            assert(Coverage::possible(i,j)==Coverage::possible(j,i));
            entries+=Coverage::possible(i,j);
        }
    }
    assert(entries==14615838);
    std::cout<<"Labels good "<<good<<", excluded "<<bad<<", ordered entries "<<entries<<"\n";
}
struct Edge{int i,p,j,q;};
static int witnessed=0,rejected=0,usedDirect=0,usedShared=0,checks=0;
// Construct a legal partial matching and keep its last free pairs as
// an independent witness. Rows after the first three can be arbitrary
// reduced words. The known edges are used for geometry only. We test
// the necessary packing condition, not existence of a zero divisor.
static void sample(int n,int m,int k){
    MapState state(n,m);
    state.rank=100000;
    V active(n*k),spare(n*(m-k));
    std::iota(active.begin(),active.end(),0);
    std::iota(spare.begin(),spare.end(),n*k);
    std::shuffle(active.begin(),active.end(),rnd);
    std::shuffle(spare.begin(),spare.end(),rnd);
    int b=std::min(n*k,4+2*int(rnd()%6)+(n*k%2));
    int d=(n*k-b)/2;
    int ext=std::min<int>(b,spare.size());
    if(ext>1)ext-=2*(rnd()%((ext>>1)+1));
    std::vector<Edge> match;
    auto compatible=[&](int a,int y){
        return a/n!=y/n&&a%n!=y%n&&state.fits(a/n,y/n,a%n,y%n);
    };
    while(!active.empty()){
        int a=active.back();active.pop_back();
        auto &pool=int(active.size())<ext?spare:active;
        auto at=std::find_if(pool.begin(),pool.end(),[&](int y){return compatible(a,y);});
        if(at==pool.end())return;
        Edge x{a/n,a%n,*at/n,*at%n};pool.erase(at);
        state.add(x.i,x.j,x.p,x.q);
        match.push_back(x);
    }
    for(int h=int(match.size());h-->d;){
        auto x=match[h];state.remove(x.i,x.j,x.p,x.q);
    }
    std::vector<V> words={{},{1},{2}};
    while(int(words.size())<n)words.push_back(letters(1+rnd()%5));
    int len=1+rnd()%9;
    for(int j=0;j<k;j++)words.push_back(letters(len+rnd()%3));
    if(rnd()%2)words.push_back(cyclic(letters(6+rnd()%5)));
    Engine::Basis base;base.r=2;base.n=n;base.k=k;
    for(auto &w:words)base.words.push_back(span(w));
    auto product=[&](int i,int p){
        V x=words[p];mul(x,words[n+i]);return x;
    };
    bool ok=true;
    std::vector<int> known;
    auto impose=[&](V r){
        r=cyclic(r);
        int z=Coverage::label(span(r));
        if(!z)ok=false;
        for(int y:known)if(!Coverage::possible(y,z))ok=false;
        known.push_back(z);
        for(size_t len=1;len<r.size();len++){
            if(r.size()%len||!std::equal(r.begin()+len,r.end(),r.begin()))continue;
            r.resize(len);
            int root=Coverage::label(span(r));
            if(!root)ok=false;
            for(int y:known)if(!Coverage::possible(y,root))ok=false;
            known.push_back(root);break;
        }
    };
    if(int(words.size())>n+k)impose(words.back());
    int actualDirect=0,actualShared=0;
    for(int h=d;h<int(match.size());h++){
        auto x=match[h];
        if(x.j<k){
            V t=product(x.i,x.p);
            mul(t,rev(product(x.j,x.q)));
            impose(t);++actualDirect;
        }else for(int j=d;j<h;j++)if(match[j].j==x.j){
            auto y=match[j];
            V t=product(x.i,x.p);
            mul(t,rev(product(y.i,y.p)));
            mul(t,words[y.q]);mul(t,rev(words[x.q]));
            impose(t);++actualShared;
        }
    }
    auto before=state.target,degree=state.degree;
    Coverage proof;
    bool hit=proof.reject(base,n,m,k,d,0,state);
    assert(before==state.target&&degree==state.degree);
    if(!proof.checks)return;
    ++checks;
    if(ok){
        assert(!hit);++witnessed;
        usedDirect+=actualDirect;usedShared+=actualShared;
    }
    if(hit)++rejected;
}
int main(){
    symbols();
    for(int j=0;j<30000;j++){
        int n=3+rnd()%8,m=n+1+rnd()%4;
        if(n*m%2)m++;
        int k=m-rnd()%3;
        sample(n,m,k);
    }
    std::cout<<"Packing tests "<<checks<<", witnessed "<<witnessed<<", rejected "<<rejected
             <<", direct "<<usedDirect<<", shared "<<usedShared<<"\n";
    assert(witnessed>500&&usedDirect>500&&usedShared>50&&rejected>500);
}
