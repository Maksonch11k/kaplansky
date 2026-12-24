#include "nogoods.hpp"
#include "tail.hpp"
#include <cassert>
#include <numeric>
#include <random>
#include <iostream>

using namespace kap;
using Edge=std::array<int,4>;
using Edges=std::vector<Edge>;
static PairRule build(const Edges& input){
    std::vector<int32_t> v;
    for(auto e:input)v.insert(v.end(),e.begin(),e.end());
    PairRule r;
    assert(r.select(v.data(),(uint64_t(1)<<input.size())-1));
    return r;
}
static bool brute(const PairRule& r,const PairRule& h){
    if(r.rows>h.rows||r.cols>h.cols)return false;
    int a[5]={0,1,2,3,4},b[5]={0,1,2,3,4};
    assert(h.rows<=5&&h.cols<=5);
    do{
        do{
            bool all=true;
            for(int i=0;i<r.count&&all;i++){
                auto e=r.edge+4*i;
                bool one=false;
                for(int j=0;j<h.count;++j)for(int y=0;y<2;++y){
                    auto f=h.edge+4*j;
                    if(a[e[0]]==f[y]&&a[e[1]]==f[y^1]&&
                       b[e[2]]==f[2+y]&&b[e[3]]==f[3-y])one=true;
                }
                all=one;
            }
            if(all)return true;
        }while(std::next_permutation(b,b+h.rows));
    }while(std::next_permutation(a,a+h.cols));
    return false;
}
int main(){
    std::mt19937 rng(9441);
    auto make=[&](){
        Edges e;
        bool used[4][4]={};
        for(int i=0;i<12;++i){
            int a=rng()%4,b=rng()%4,p=rng()%4,q=rng()%4;
            if(a==b||p==q||used[a][p]||used[b][q])continue;
            used[a][p]=used[b][q]=true;
            e.push_back({a,b,p,q});
        }
        return e;
    };
    int yes=0,no=0;
    for(int round=0;round<3000;++round){
        Edges e=make(),f=make();
        if(e.empty()||f.empty())continue;
        if(round%2){
            f=e;
            std::shuffle(f.begin(),f.end(),rng);
            for(auto& x:f){
                x[0]=23-2*x[0];x[1]=23-2*x[1];x[2]+=90;x[3]+=90;
                if(rng()%2)std::swap(x[0],x[1]),std::swap(x[2],x[3]);
            }
            if(round%3&&e.size()>1)e.pop_back();
        }
        auto p=build(e),q=build(f);
        int budget=100000;
        bool found=p.embeds(q,budget);
        assert(found==brute(p,q));
        if(found){++yes;if(p.count==q.count)assert(p.shape()==q.shape());}
        else ++no;
        int none=0;assert(!p.embeds(q,none));
    }
    assert(yes&&no);
    // Opposite edges imply a nonidentity quotient squares to 1.
    // The consecutive edges only force a cyclic subgroup for 3 rows.
    PairRule portable=build({{0,1,0,1},{0,1,1,0}});
    PairRule specific=build({{0,1,0,1},{0,1,1,2}});
    RuleBank bank;
    assert(bank.prove(portable)==1&&bank.prove(specific)==2);
    int32_t buf[73];
    int len=specific.pack(buf);
    assert(!bank.import(buf,len,true));
    buf[0]=3;assert(bank.import(buf,len,true));
    assert(bank.match(specific,3)&&!bank.match(specific,4));
    assert(!bank.match(portable,3));
    len=portable.pack(buf);assert(bank.import(buf,len,true));
    auto renamed=build({{8,5,14,4},{8,5,4,14}});
    assert(bank.match(renamed,3)&&bank.match(renamed,128));
    assert(!bank.import(buf,len-1,true));
    buf[3]=INT32_MIN;assert(!bank.import(buf,len,true));
    int32_t E[]={0,1,0,1, 0,1,1,0, 0,1,2,3, 0,1,3,2, 1,2,4,2};
    Nogoods job;
    RuleBank fresh;
    int learned=0;
    int d=job.learn(fresh,5,E,5,[&](const PairRule& p){
        ++learned;assert(p.count==2&&!p.allRows);
        for(int j=0;j<p.count;++j){
            PairRule sub;
            assert(sub.select(p.edge,3u^(1u<<j)));
            assert(!fresh.prove(sub));
        }
    },true);
    assert(d==2&&learned==1&&job.removed==2&&job.jumps==1);
    assert(job.check(fresh,5,E,2,true)==2);
    assert(job.check(fresh,6,E,5,true)>0);
    // Exact positive subsets only. The table index may collide.
    EquationCache memo;
    EquationCache::Key a{17,12},b{19,17,13,12},c{19,17,13,11};
    memo.save(a,0);assert(!memo.subset(b));
    memo.save(a,1);assert(memo.subset(b)&&!memo.subset(c));
    memo.save({19,17,11},1);assert(memo.subset(c));
    std::cout<<"Nogoods: brute embeddings "<<yes<<" yes / "<<no<<" no, scope, minimization, rollback, subset OK\n";
}
