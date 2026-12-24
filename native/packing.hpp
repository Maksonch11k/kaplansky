#pragma once
#include "tail.hpp"
namespace kap {
// Free cells that cannot match any existing cell need a new column.
// Keep a clique whose members also cannot share a future column.
// Only an algebraic proof or a necessary geometric condition excludes a
// partner. On a miss, the bound may weaken but it cannot increase.
struct Packing {
    static constexpr int maxMissing=14, maxCells=56;
    static bool eligible(int t,int b){
        return t>=2&&t<=maxMissing&&b>t&&b>=8&&b<=maxCells;
    }
    int checks=0,blocked=0,probes=0,hits=0;
    template<class Prove>
    bool reject(const Engine::Basis &base,int n,int m,int d,int first,MapState& state,
                Charts& charts,EquationCache& memo,Prove prove){
        const int k=base.k,t=m-k,b=n*k-2*d;
        if(base.r!=2||k<1||base.n!=n||!eligible(t,b)||
           base.words.size()<=size_t(n+k))return false;
        auto w=base.words.data();
        EquationCache::Key key;
        for(size_t j=n+k;j<base.words.size();j++)if(!memo.extend(key,w[j]))return false;
        if(key.f)return false;
        for(int i=0;i<n+k;++i)if(w[i].n>32)return false;
        Charts::Product a[maxCells];
        int order[maxCells],size=0;
        for(int v=first;v<n*k;v++)if(state.target[v]<0){
            if(size>=b)return false;
            auto& p=a[size];
            p.col=v/n;p.row=v%n;
            for(auto x:w[p.row])p.push(x);
            for(auto x:w[n+p.col])p.push(x);
            int i=size;
            while(i&&a[order[i-1]].len>p.len){order[i]=order[i-1];--i;}
            order[i]=size++;
        }
        if(size!=b)return false;
        ++checks;
        int credit=80;
        Charts::Prefix prefix;
        auto valid=[&](Word h){
            if(!h.n)return true;
            if(charts.reject(base,h,&prefix))return false;
            auto here=key;
            bool cache=memo.extend(here,h);
            if(!cache)return true;
            int hit=memo.lookup(here);
            if(hit>=0){++hits;return !hit;}
            if(credit<=0)return true;
            --credit;++probes;
            bool bad=prove(base,h);
            memo.save(here,bad);
            return !bad;
        };
        int keep[maxMissing+1],used=0,skip=0;
        uint64_t linked=0;
        for(int i=0;i<b&&b-i+used>t;i++){
            if((linked>>i)&1)continue;
            const auto &x=a[order[i]];
            bool match=false;
            for(int j=0;j<b;j++){
                const auto &y=a[order[j]];
                if(y.col==x.col||y.row==x.row)continue;
                Charts::Pair pair;
                if(!state.prospect(x.col,y.col,x.row,y.row)||!valid(pair.direct(x,y)))continue;
                match=true;linked|=uint64_t(1)<<j;break;
            }
            // If X=a_s C and Y=a_r C, then XY^-1 a_r a_s^-1=1.
            // Test the two geometric constraints separately. Ignoring
            // conflicts between them only admits additional assignments.
            for(int z=0;z<used&&!match;z++){
                const auto &y=a[order[keep[z]]];
                for(int s=0;s<n&&!match;s++)if(s!=x.row&&state.prospect(x.col,k,x.row,s)){
                    for(int r=0;r<n;r++)if(r!=s&&r!=y.row&&state.prospect(y.col,k,y.row,r)){
                        Charts::Pair p;p.set(x,y);
                        for(int v:w[r])p.push(v);
                        for(int h=w[s].n;h;)p.push(-w[s][--h]);
                        if(valid(p.value())){match=true;break;}
                    }
                }
            }
            if(!match){
                keep[used++]=i;
                if(used>t){++blocked;return true;}
            }else if(++skip>=20)break;
        }
        return false;
    }
};
}
