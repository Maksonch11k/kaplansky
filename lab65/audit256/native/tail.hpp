#pragma once
#include "charts.hpp"
#include "chains63.hpp"
#include "orbits.hpp"
namespace kap {
// The key records all equations, in a fixed dense alphabet per table.
// Neither the support nor a pivot index is part of an algebraic proof.
// A miss cached as 0 only waives an optional check for the same equations.
struct EquationCache{
    using U=uint64_t;
    struct Key{U a=0,b=0,c=0,d=0,e=0,f=0;};
    static constexpr int bits=16;
    static constexpr U high=U(1)<<63;
    std::unique_ptr<Key[]> table;
    static U normal(kap::Word w){
        if(w.n<=0||w.n>31)return 0;
        return kap::Orbits::normal(kap::Orbits::pack(w),w.n,U(1)<<(2*w.n));
    }
    // The rank-three alphabet uses a marker above three bits per
    // letter. Cyclic conjugation and inversion preserve each equation.
    static U pack3(Word u){
        if(u.n<1||u.n>20)return 0;
        U a=0,b=0;
        for(int i=0;i<u.n;i++){
            int x=u[i];if(!x||x>3||x< -3)return 0;
            a=(a<<3)|U(x+3);
            b|=U(3-x)<<(3*i);
        }
        const U top=U(1)<<(3*u.n),mask=top-1;
        U v=mask;
        for(int i=0;i<u.n;i++){
            v=std::min(v,std::min(a,b));
            a=(a>>3)|((a&7)<<(3*u.n-3));
            b=(b>>3)|((b&7)<<(3*u.n-3));
        }
        return top|v;
    }
    static bool extend(Key &k,kap::Word w,int rank=2){
        if(k.f)return false;
        U u=rank==2?normal(w):pack3(w);
        if(!u)return false;
        if(u>k.a)std::swap(k.a,u);
        if(u>k.b)std::swap(k.b,u);
        if(u>k.c)std::swap(k.c,u);
        if(u>k.d)std::swap(k.d,u);
        if(u>k.e)std::swap(k.e,u);
        k.f=u;
        return true;
    }
    static int index(Key k){
        return int((k.a*0x9e3779b97f4a7c15ull+k.b*0xbf58476d1ce4e5b9ull+k.c*0x94d049bb133111ebull+k.d*0xd6e8feb86659fd93ull
                    +k.e*0x381fc257ba53a721ull+k.f*0xb5e0120b6a48ee27ull)>>(64-bits));
    }
    int lookup(Key k){
        if(!table)return -1;
        const auto &e=table[index(k)];
        if((e.a&~high)!=k.a||e.b!=k.b||e.c!=k.c||e.d!=k.d||e.e!=k.e||e.f!=k.f)return -1;
        return int(e.a>>63);
    }
    // If even one two- or three-premise subset is impossible, every
    // stronger set is impossible too. Only positive proofs qualify.
    bool subset(Key k)const{
        if(!k.c||!table)return false;
        U words[6]={k.a,k.b,k.c,k.d,k.e,k.f};
        const int n=k.f?6:k.e?5:k.d?4:3;
        for(int i=0;i<n;++i)for(int j=i+1;j<n;++j){
            Key pair{words[i],words[j]};
            if(const auto& e=table[index(pair)];
               e.a==(pair.a|high)&&e.b==pair.b&&!e.c)return true;
            if(n>3)for(int h=j+1;h<n;++h){
                Key tri{words[i],words[j],words[h]};
                if(const auto& e=table[index(tri)];
                   e.a==(tri.a|high)&&e.b==tri.b&&e.c==tri.c&&!e.d)return true;
            }
        }
        return false;
    }
    void save(Key k,int answer){
        if(!table)table.reset(new Key[1<<bits]());
        auto &e=table[index(k)];
        e=k;if(answer)e.a|=high;
    }
};

#include "local_distinct64.hpp"
// Test the existence of the first few pairs of a perfect matching,
// in a new order. The outer DFS and its cursor never change order.
struct Tail {
    int checks=0,blocked=0,probes=0,hits=0,subsets=0;
    bool reuse=false,distinct=false;
    Engine::Basis mini;
    // Reserve a column without choosing the row of its
    // first partner. Only a second partner fixes its two distinct rows.
    // The remaining products then join the active list.
    template<int n,class Prove>
    bool deferred(const Engine::Basis &base,int m,int depth,int first,
                  MapState& state,Charts& charts,EquationCache& memo,Prove prove){
        constexpr int limit=64;
        constexpr int cap=2048;
        static_assert(n==3||n==5);
        constexpr int maxPending=n==3?7:3;
        const int k=base.k,missing=m-k,b=n*k-2*depth;
        if(base.n!=n||(base.r!=2&&!(n==5&&base.r==3))||k<1||
           missing<(n==3?2:1)||missing>maxPending||b<6||
           b+n*missing>limit||base.words.size()<size_t(k+n))return false;
        int num=int(base.words.size())-k-n;
        if(num==0)return false;
        if(base.r==3){
            unsigned marks=0;
            for(int i=0;i<n;++i){
                auto v=base.words[i];
                if(!v.n)marks|=1;
                else if(v.n==1&&v[0]>0&&v[0]<=3)marks|=1u<<v[0];
            }
            if(marks!=15)return false;
        }
        const int levels=missing+3;
        const auto w=base.words.data();
        for(int i=0;i<k+n;i++)if(w[i].n>32)return false;
        Charts::Product a[limit];
        int order[limit],size=0;
        for(int v=first;v<n*k;v++)if(state.target[v]<0){
            if(size>=b)return false;
            auto& p=a[size];p.col=v/n;p.row=v%n;
            for(int x:w[p.row])p.push(x);
            for(int x:w[n+p.col])p.push(x);
            int i=size;
            while(i&&a[order[i-1]].len>p.len){order[i]=order[i-1];--i;}
            order[i]=size++;
        }
        if(size!=b)return false;
        ++checks;
        int credit=cap, pending[maxPending]{};
        mini.n=mini.k=0;mini.r=base.r;
        mini.words.assign(w+n+k,w+base.words.size());
        EquationCache::Key startKey;
        bool cacheable=true;
        for(auto rel:mini.words)if(!memo.extend(startKey,rel,base.r)){cacheable=false;break;}
        Charts::Prefix prefix;
        LocalDistinct64 support;
        const bool check=distinct&&n>=5&&n<=8;
        if(check)support.init(base);
        Engine::Basis prime;
        bool lift=cacheable&&num==base.r-1;
        if(lift){prime.n=prime.k=0;prime.r=base.r;prime.words=mini.words;}
        // Prioritize products with the shortest total length of potential direct
        // partners. A score affects ordering only.
        if(b>=12&&(n==5||lift)){
            int score[limit]{};
            for(int i=0;i<b;i++)for(int j=i+1;j<b;j++){
                const auto& x=a[order[i]];const auto& y=a[order[j]];
                if(y.col==x.col||y.row==x.row)continue;
                Charts::Pair pair;auto u=Engine::root(pair.direct(x,y));
                if(u.n){
                    if(charts.reject(mini,u,&prefix))continue;
                    auto next=startKey;
                    if(memo.extend(next,u,base.r)&&memo.lookup(next)>0)continue;
                }
                if(n==5&&!state.prospect(x.col,y.col,x.row,y.row))continue;
                int cost=n==3?1:std::max(1,u.n);score[i]+=cost;score[j]+=cost;
            }
            for(int i=1;i<b;i++)for(int j=i;j&&score[j]<score[j-1];--j){
                std::swap(score[j],score[j-1]);std::swap(order[j],order[j-1]);
            }
        }
        auto possible=[&](auto&& self,int start,int d,uint64_t used,
                          EquationCache::Key key,bool valid,int end,int width)->bool{
            while(start<end&&(used>>start&1))++start;
            if(start==end||d>=levels||--credit<0)return true;
            const auto &x=a[order[start]];
            auto test=[&](Word u,auto extend)->bool{
                auto here=key;
                bool cache=valid;
                if(u.n){
                    if(charts.reject(mini,u,&prefix))return false;
                    if(--credit<0)return true;
                    cache=valid&&memo.extend(here,u,base.r);
                    int hit=cache?memo.lookup(here):-1;
                    if(hit>=0)++hits;
                    if(hit>0)return false;
                    if(check&&support.conflict(support.encode(u,base.r)))return false;
                    if(hit<0){
                        if(cache&&reuse&&memo.subset(here)){++subsets;return false;}
                        // Test just the inherited relator with this
                        // candidate, sharing a success across siblings.
                        if(lift&&int(mini.words.size())>num){
                            auto light=startKey;
                            if(memo.extend(light,u,base.r)){
                                int h=memo.lookup(light);
                                if(h>0)return false;
                                if(h<0){
                                    ++probes;
                                    bool bad=prove(prime,u,&light);memo.save(light,bad);
                                    if(bad)return false;
                                }
                            }
                        }
                        ++probes;
                        const bool bad=prove(mini,u,cache?&here:nullptr);
                        if(cache)memo.save(here,bad);
                        if(bad)return false;
                    }
                }
                if(d+1>=levels)return true;
                if(u.n)mini.words.push_back(u);
                bool feasible=extend(here,cache);
                if(u.n){mini.words.pop_back();prefix.rewind(int(mini.words.size()));}
                return feasible;
            };
            for(int j=start+1;j<end;j++){
                if(used>>j&1)continue;
                const auto& y=a[order[j]];
                if(y.col==x.col||y.row==x.row||!state.prospect(x.col,y.col,x.row,y.row))continue;
                Charts::Pair pair;
                if(test(Engine::root(pair.direct(x,y)),[&](EquationCache::Key here,bool cache){
                    state.add(x.col,y.col,x.row,y.row);
                    bool feasible=self(self,start+1,d+1,used|(uint64_t(1)<<j),here,cache,end,width);
                    state.remove(x.col,y.col,x.row,y.row);
                    return feasible;
                }))return true;
            }
            for(int c=k;c<width;c++)if(pending[c-k]){
                const auto &anchor=a[pending[c-k]-1];
                // At three rows the two contacts cannot originate from
                // one column. At five rows we must consider that case.
                if(n==3&&anchor.col==x.col)continue;

                for(int s=0;s<n;s++)if(s!=anchor.row&&state.prospect(anchor.col,c,anchor.row,s))
                for(int r=0;r<n;r++)if(r!=s&&r!=x.row&&state.prospect(x.col,c,x.row,r)){
                    // anchor=A_s C and X=A_r C imply X anchor^-1 A_s A_r^-1=1.
                    Charts::Pair pair;pair.set(x,anchor);
                    for(auto v:w[s])pair.push(v);
                    for(int t=w[r].n;t;)pair.push(-w[r][--t]);
                    if(test(pair.value(),[&](EquationCache::Key here,bool cache){
                        int z=end;
                        for(int q=0;q<n;q++)if(q!=s&&q!=r){
                            if(z>=limit||w[q].n+w[s].n+anchor.len>64)return true;
                            auto& p=a[z];p.col=c;p.row=q;p.len=0;
                            for(auto v:w[q])p.push(v);
                            for(int t=w[s].n;t;)p.push(-w[s][--t]);
                            for(int t=0;t<anchor.len;t++)p.push(anchor.buf[t]);
                            order[z]=z;++z;
                        }
                        int saved=pending[c-k];pending[c-k]=0;
                        state.add(anchor.col,c,anchor.row,s);
                        if(!state.prospect(x.col,c,x.row,r)){
                            state.remove(anchor.col,c,anchor.row,s);
                            pending[c-k]=saved;
                            return false;
                        }
                        state.add(x.col,c,x.row,r);
                        bool feasible=self(self,start+1,d+1,used,here,cache,z,width);
                        state.remove(x.col,c,x.row,r);
                        state.remove(anchor.col,c,anchor.row,s);
                        pending[c-k]=saved;
                        return feasible;
                    }))return true;
                }
            }
            if(width<m){
                pending[width-k]=order[start]+1;
                bool feasible=self(self,start+1,d+1,used,key,valid,end,width+1);
                pending[width-k]=0;
                if(feasible)return true;
            }
            return false;
        };
        if(possible(possible,0,0,0,startKey,cacheable,b,k))return false;
        ++blocked;return true;
    }
    template<class Prove>
    bool reject(const Engine::Basis& base,int n,int m,int depth,int first,
                MapState& state,Charts& charts,EquationCache& memo,bool extended,Prove prove,bool enhanced=false){
        if(n==3&&extended&&base.k+1<m)return deferred<3>(base,m,depth,first,state,charts,memo,prove);
        if(n==5&&m==12&&extended&&base.k<m&&(base.r==3||base.k+1<m))
            return deferred<5>(base,m,depth,first,state,charts,memo,prove);
        constexpr int limit=48;
        if((base.r!=2&&base.r!=3)||base.n!=n||base.k<1||base.k>m)return false;
        const int k=base.k,missing=m-k,words=n+k,levels=missing?4:3;
        const int b=n*k-2*depth;
        if(b<6||b+n*missing>limit||missing>1||base.words.size()<size_t(words))return false;
        if(missing&&(!extended||base.words.size()==size_t(words)))return false;
        const auto w=base.words.data();
        if(base.r==3){
            if(!extended||missing||base.words.size()<size_t(words+2))return false;
            // impose uses the marks 1,x,y,z. Require each to be an actual
            // distinct row label, even when the parent has changed basis.
            unsigned marks=0;
            for(int i=0;i<n;++i){
                if(!w[i].n)marks|=1;
                else if(w[i].n==1&&w[i][0]>0&&w[i][0]<=3)marks|=1u<<w[i][0];
            }
            if(marks!=15)return false;
        }
        for(int i=0;i<words;++i)if(w[i].n>32)return false;
        Charts::Product a[limit];
        int order[limit],size=0;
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
        // Reorder only the first few temporary products. Estimate
        // equation length after cancelling common suffix and prefix.
        // Scores have no bearing on the proof or the outer DFS.
        // Keep shortest-first for long, thin rectangles where the
        // ranking work costs more than the saved group trials.
        const bool scoreSmall=(n==5||(n==4&&base.r==2))&&Chains63::twoPaths(n,m);
        if(b>=14&&(scoreSmall||(base.r==2&&n>=6&&n==m))){
            // In the five-row case long HLT probes dominate. Penalize
            // long equations more and allow both rank-two and rank-three
            // bases. Even a zero score still requires an exhaustive test.
            const int count=n==5?std::min(b,16):8;
            int score[16]{};
            for(int i=0;i<count;i++){
                const auto &x=a[order[i]];
                for(int j=0;j<b;j++){
                    const auto &y=a[order[j]];
                    if(y.col==x.col||y.row==x.row||
                       !state.prospect(x.col,y.col,x.row,y.row))continue;
                    int l=0,r=0,z=std::min(x.len,y.len);
                    while(l<z&&x.buf[l]==y.buf[l])++l;
                    while(l+r<z&&x.buf[x.len-1-r]==y.buf[y.len-1-r])++r;
                    int len=x.len+y.len-2*(l+r);
                    if(len>4||!len){
                        const int cost=std::max(1,len);
                        score[i]+=n==5?cost*cost:cost;
                    }
                }
                if(missing)score[i]+=n*x.len;
            }
            for(int i=1;i<count;i++)for(int j=i;j>0&&score[j]<score[j-1];--j){
                std::swap(score[j],score[j-1]);std::swap(order[j],order[j-1]);
            }
        }
        ++checks;
        // More budget only where the number of prospective pairs is large.
        int credit=enhanced && b+n*missing>=20 ? 2048 : 200;
        mini.n=mini.k=0;mini.r=base.r;
        mini.words.assign(w+words,w+base.words.size());
        EquationCache::Key startKey;
        bool cacheable=true;
        for(auto rel:mini.words)if(!memo.extend(startKey,rel,base.r)){cacheable=false;break;}
        Charts::Prefix prefix;
        LocalDistinct64 support;
        const bool check=distinct&&n>=5&&n<=8;
        if(check)support.init(base);
        auto possible=[&](auto&& self,int start,int d,uint64_t used,
                          EquationCache::Key key,bool valid,int end,int width)->bool{
            while(start<end&&(used>>start&1))++start;
            if(start==end||d>=levels||--credit<0)return true;
            const auto &x=a[order[start]];
            for(int j=start+1;j<end;j++){
                if(used>>j&1)continue;
                const auto &y=a[order[j]];
                if(y.col==x.col||y.row==x.row||
                   !state.prospect(x.col,y.col,x.row,y.row))continue;
                Charts::Pair pair;
                auto u=Engine::root(pair.direct(x,y));
                auto here=key;
                bool cache=valid;
                if(u.n){
                    if(charts.reject(mini,u,&prefix))continue;
                    if(--credit<0)return true;
                    cache=valid&&memo.extend(here,u,base.r);
                    int hit=cache?memo.lookup(here):-1;
                    if(hit>=0)++hits;
                    if(hit>0)continue;
                    if(check&&support.conflict(support.encode(u,base.r)))continue;
                    if(hit<0){
                        if(cache&&reuse&&memo.subset(here)){++subsets;continue;}
                        ++probes;
                        const bool bad=prove(mini,u,cache?&here:nullptr);
                        if(cache)memo.save(here,bad);
                        if(bad)continue;
                    }
                }
                if(d+1>=levels||2*d+2==n*m-2*depth)return true;
                // Keep the original basis. The temporary relation points
                // into pair (or a), both live throughout the recursive call.
                if(u.n)mini.words.push_back(u);
                state.add(x.col,y.col,x.row,y.row);
                bool feasible=self(self,start+1,d+1,used|(uint64_t(1)<<j),here,cache,end,width);
                state.remove(x.col,y.col,x.row,y.row);
                if(u.n){mini.words.pop_back();prefix.rewind(int(mini.words.size()));}
                if(feasible)return true;
            }
            // The last unused column may also contain the partner of X.
            // X = a_row C fixes C, so all its other products are known.
            // Appended products do not change indices in the used mask.
            if(width<m)for(int row=0;row<n;++row){
                if(row==x.row||!state.prospect(x.col,width,x.row,row))continue;
                if(d+1>=levels||--credit<0)return true;
                int next=end;
                for(int q=0;q<n;q++)if(q!=row){
                    if(next>=limit||w[q].n+w[row].n+x.len>64)return true;
                    auto &p=a[next];p.col=width;p.row=q;p.len=0;
                    for(auto v:w[q])p.push(v);
                    for(int t=w[row].n;t;)p.push(-w[row][--t]);
                    for(int t=0;t<x.len;t++)p.push(x.buf[t]);
                    order[next]=next;next++;
                }
                state.add(x.col,width,x.row,row);
                bool feasible=self(self,start+1,d+1,used,key,valid,next,width+1);
                state.remove(x.col,width,x.row,row);
                if(feasible)return true;
            }
            return false;
        };
        if(possible(possible,0,0,0,startKey,cacheable,b,k))return false;
        ++blocked;return true;
    }
};
} // namespace kap
