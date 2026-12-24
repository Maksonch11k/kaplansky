#pragma once
#include "kap_engine.hpp"
#include "map_state.hpp"
#include <memory>

namespace kap {
// Look for a set of unpaired products which require distinct new columns.
// Only successful implications are used. See proofs/RESIDUAL_RU.md.
class ForcedColumns {
    static constexpr int maxLength=36, maxFree=64;
    struct Product {
        int cell, n;
        int32_t p[2*maxLength];
        void set(int at,Word a,Word b){
            cell=at;n=0;
            for(int x:a)p[n++]=x;
            for(int x:b){
                if(n&&p[n-1]==-x)--n;
                else p[n++]=x;
            }
        }
        Word value()const{return {p,n};}
    };
    struct Equation {
        int32_t letters[6*maxLength];
        int n=0;
        void push(int x){
            if(n&&letters[n-1]==-x)--n;
            else letters[n++]=x;
        }
        void mul(Word w){for(int x:w)push(x);}
        void inv(Word w){for(int i=w.n;i;)push(-w[--i]);}
        Word get(Word x,Word y,Word s,Word r){
            // X=s*C, Y=r*C  =>  X Y^-1 r s^-1 = 1.
            mul(x);inv(y);
            if(r.n)mul(r);
            if(s.n)inv(s);
            return Engine::root({letters,n});
        }
    };
    struct Entry {uint64_t key=0;int epoch=0;bool rejected=false;};
    struct Cache {
        Product cells[maxFree];
        Entry table[4096];
        std::vector<int> data;
        int epoch=0;
        // Exact presentation only. The generator marks in impose() are
        // 1,x1,...,xr. Coordinates of other rows and columns are not used.
        void select(const Engine::Basis &b){
            auto start=b.words.data()+b.n+b.k;
            const int count=int(b.words.size())-b.n-b.k;
            size_t j=0;
            auto same=[&](int a){return j<data.size()&&data[j++]==a;};
            bool ok=same(b.r);
            for(int i=0;i<count&&ok;i++){
                ok=same(start[i].n);
                if(ok)for(int x:start[i])if(!same(x)){ok=false;break;}
            }
            if(ok&&j==data.size())return;
            ++epoch;
            data.clear();data.push_back(b.r);
            for(int i=0;i<count;i++){
                data.push_back(start[i].n);
                for(int x:start[i])data.push_back(x);
            }
        }
    };
    std::unique_ptr<Cache> cache;
public:
    static bool share(int n,int m){return (n==7&&m==10)||(n==6&&m==12);}
    int checked=0,probes=0,blocked=0;
    template<class Prove>
    bool reject(const Engine::Basis &b,int n,int m,int active,int depth,int first,
                MapState &state,int tested,Prove prove){
        const int missing=m-active,k=n*active-2*depth;
        // Limits affect only when a proof is attempted. With few options
        // for the next pair, the normal traversal is usually cheaper.
        if(b.r<2||b.r>3||k<=missing||k<12||k>maxFree||missing<1||missing>12||
           state.rank<(n==m?5:21)||b.n!=n||b.k!=active||
           b.words.size()<size_t(n+active+b.r-1)||depth<=n)return false;
        // Give the inexpensive ancestor checks the first chance on
        // short slices. Larger supports can already benefit from testing
        // a rank-two presentation with multiple relations here.
        const bool shared=share(n,m);
        if(!shared&&tested<=64&&(b.r>2||k>32||(n<9&&b.words.size()!=size_t(n+active+1))))return false;
        // Most repeated pair certificates in this regime are already
        // available from the tail. Cap the expanded budget before narrowing.
        int credit=int(std::min<int64_t>(1<<29,(shared?25LL:1LL)*(1800+tested/6)))-probes;
        if(credit<=0)return false;
        for(auto w:b.words)if(w.n>maxLength)return false;
        if(!cache)cache.reset(new Cache);
        cache->select(b);
        Product *a=cache->cells;
        int count=0;
        for(int i=first;i<n*active;i++)if(state.target[i]<0){
            if(count>=k)return false;
            a[count++].set(i,b.words[i%n],b.words[n+i/n]);
        }
        if(count!=k)return false;
        ++checked;
        int budget=std::min(credit,1600);
        auto different=[&](Word x,Word y,Word s=Word{},Word r=Word{}){
            Equation eq;
            Word w=eq.get(x,y,s,r);
            if(!w.n)return false;
            if(b.r==2&&w.n<=4)return true;
            Entry* line=nullptr;
            uint64_t code=1;
            if(w.n<=21){
                // The alphabet is ±1, ±2, ±3. The leading one is retained.
                for(int z:w)code=code*8+(z+3);
                line=&cache->table[(code*0x9e3779b97f4a7c15ull)>>52];
                if(line->epoch==cache->epoch&&line->key==code)return line->rejected;
            }
            if(!budget)return false;
            ++probes;--budget;
            const bool impossible=prove(b,w);
            if(line)*line={code,cache->epoch,impossible};
            return impossible;
        };
        int keep[maxFree],used=0,skips=0;
        uint64_t linked=0;
        for(int i=0;i<k&&k-i+used>missing&&budget;i++){
            if((linked>>i)&1)continue;
            const int x=a[i].cell,p=x%n;
            const Word v=a[i].value();
            bool can=false;
            for(int j=0;j<k;j++){
                const int y=a[j].cell,q=y%n;
                if(x/n==y/n||p==q||!state.fits(x/n,y/n,p,q))continue;
                if(!different(v,a[j].value())){
                    can=true;linked|=uint64_t(1)<<j;break;
                }
            }
            if(!can){
                bool fresh=false;
                for(int s=0;s<n;s++)if(s!=p&&state.fits(x/n,active,p,s)){fresh=true;break;}
                if(!fresh){++blocked;return true;}
            }
            for(int z=0;z<used&&!can;z++){
                const int j=keep[z],y=a[j].cell,q=y%n;
                for(int s=0;s<n&&!can;s++)if(s!=p&&state.fits(x/n,active,p,s)){
                    // All unseen columns are interchangeable. Test occupancy
                    // and the geometric restrictions on the two pairs jointly.
                    state.add(x/n,active,p,s);
                    for(int r=0;r<n;r++)if(r!=s&&r!=q&&state.fits(y/n,active,q,r)){
                        if(!different(v,a[j].value(),b.words[s],b.words[r])){can=true;break;}
                    }
                    state.remove(x/n,active,p,s);
                }
            }
            if(!can){
                keep[used++]=i;
                if(used>missing){++blocked;return true;}
            }else if(++skips>=16)break;
        }
        return false;
    }
};
}
