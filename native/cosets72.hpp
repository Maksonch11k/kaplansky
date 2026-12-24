#pragma once
#include "kap_engine.hpp"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <vector>

// Necessary projection of (P(a)+b Q(a)) beta on H and bH, H=<a>.
// All branches, including the two-way coset case, are detailed in
// proofs/COSETS72_RU.md. A timeout is always inconclusive.
namespace kap {
struct Cosets72 {
    using V=std::vector<int>;
    static constexpr int lane=1<<20;
    struct Move{V offset;int anchor;bool power;};
    V p,q,d,first,second;
    std::vector<Move> moves[2];
    V buffer[8];
    int remaining=0,width=0,probes=0,limit=5000000,capacity[2]{},sum=0;
    bool unknown=false;
    static V multiply(const V& a,const V& b){
        V out,s;
        for(int x:a)for(int y:b)s.push_back(x+y);
        std::sort(s.begin(),s.end());
        for(int x:s){
            if(out.empty()||x!=out.back())out.push_back(x);
            else out.pop_back();
        }
        return out;
    }
    void add(V stamp,bool power){
        std::sort(stamp.begin(),stamp.end());
        int lo=int(std::lower_bound(stamp.begin(),stamp.end(),lane/2)-stamp.begin());
        capacity[0]=std::max(capacity[0],lo);
        capacity[1]=std::max(capacity[1],int(stamp.size())-lo);
        sum=std::max(sum,int(stamp.size()));
        for(int x:stamp){
            V relative;
            for(int y:stamp)relative.push_back(y-x);
            auto& target=moves[x>=lane/2];
            if(!power&&std::any_of(target.begin(),target.end(),[&](const Move& t){
                return !t.power&&t.offset==relative;
            }))continue;
            target.push_back({std::move(relative),x,power});
        }
    }
    // Any surviving term requires a stamp containing it. We may choose
    // its translation by that term. Extra unused columns are allowed.
    bool can(const V& odd,int left){
        if(odd.empty())return true;
        if(!left||odd.size()>size_t(left*sum))return false;
        int n0=int(std::lower_bound(odd.begin(),odd.end(),lane/2)-odd.begin());
        if(n0>left*capacity[0]||int(odd.size())-n0>left*capacity[1])return false;
        int x=odd.front();
        for(const auto& move:moves[x>=lane/2]){
            if(++probes>limit){unknown=true;return true;}
            if(move.power&&std::binary_search(d.begin(),d.end(),x-move.anchor))continue;
            const auto& v=move.offset;
            if(left==1&&odd.size()!=v.size())continue;
            V& next=buffer[left];
            next.clear();
            size_t i=0,j=0;
            while(i<odd.size()||j<v.size()){
                if(j==v.size()||(i<odd.size()&&odd[i]<v[j]+x))next.push_back(odd[i++]);
                else if(i==odd.size()||odd[i]>v[j]+x)next.push_back(v[j++]+x);
                else {++i;++j;}
            }
            if(can(next,left-1))return true;
        }
        return false;
    }
    static int mod(int x,int l){x%=l;return x<0?x+l:x;}
    bool single(const V& a,const V& b,const V& y,int l,int sign){
        moves[0].clear();moves[1].clear();capacity[0]=capacity[1]=sum=0;
        add(a,true);
        for(int t=0;t<l;t++){
            V s;
            for(int x:b)if(x%l==t)s.push_back(sign*x);
            add(std::move(s),false);
        }
        return can(y,remaining);
    }
    bool both(int l,int sign,int residue=-1,int delta=0){
        moves[0].clear();moves[1].clear();
        capacity[0]=capacity[1]=sum=0;
        V a=p,y=first;
        for(int x:q)a.push_back(x+lane);
        for(int x:second)y.push_back(x+lane);
        add(std::move(a),true);
        for(int t=0;t<l;t++){
            V s;
            for(int x:q)if(x%l==t)s.push_back(sign*x);
            if(residue<0){add(std::move(s),false);s.clear();}
            for(int x:p)if(mod(x-std::max(0,residue),l)==t)s.push_back(lane+delta+sign*x);
            add(std::move(s),false);
        }
        return can(y,remaining);
    }
    static bool normalize(V& v){
        if(v.empty())return false;
        std::sort(v.begin(),v.end());
        int shift=v.front();
        for(int& x:v)x-=shift;
        return std::adjacent_find(v.begin(),v.end())==v.end()&&v.back()<=24;
    }
    bool excludes(V P,V Q,V D,int m){
        p=std::move(P);q=std::move(Q);d=std::move(D);
        probes=0;unknown=false;
        remaining=m-int(d.size());
        if(remaining<0||remaining>6||!normalize(p)||!normalize(q)||!normalize(d))return false;
        width=std::max(p.back(),q.back());
        first=multiply(p,d);second=multiply(q,d);
        // No non-trivial intersection, or index larger than the spans.
        // Each outside column contributes at most one term on either
        // projected orbit. Solve each separately, allowing both.
        if(single(p,q,first,width+1,1)&&single(q,p,second,width+1,1))return false;
        if(unknown)return false;
        const int bound=d.back()+(remaining+1)*width;
        for(int l=2;l<=width;l++)for(int sign:{-1,1}){
            if(unknown)return false;
            if(!single(p,q,first,l,sign)||!single(q,p,second,l,sign))continue;
            if(both(l,sign))return false;
            if(sign<0)continue;
            for(int s=0;s<l;s++){
                // Include one representative beyond the bound for every
                // congruence class. A two-way edge implies 2s+delta=0 mod l.
                for(int delta=-bound-l;delta<=bound+l;delta++)
                    if(mod(2*s+delta,l)==0&&both(l,1,s,delta))return false;
            }
        }
        return !unknown;
    }
    // The following tests need only free reductions, not a solution of
    // the word problem. Restrict recognition to a cyclically reduced
    // literal root of B[1]. A missed shape gives no rejection.
    static int exponent(const V& w,const V& a){
        if(w.empty())return 0;
        const int n=int(a.size());
        if(w.size()%n)return 999;
        bool direct=true,inverse=true;
        for(size_t i=0;i<w.size();i++){
            direct&=w[i]==a[i%n];
            inverse&=w[i]==-a[n-1-i%n];
        }
        int k=int(w.size())/n;
        return direct?k:inverse?-k:999;
    }
    bool reject(const Engine::Basis& base,int m){
        int n=base.n,k=base.k;
        if(base.r!=2||k<2||k>m||m-k>6||base.words.size()!=size_t(n+k))return false;
        auto get=[&](int i){auto w=base.words[i];return V(w.begin(),w.end());};
        const auto firstB=get(n+1);
        if(firstB.empty()||firstB.size()>64||firstB.front()==-firstB.back())return false;
        V a;
        for(size_t z=1;z<=firstB.size();z++)if(firstB.size()%z==0){
            a=V(firstB.begin(),firstB.begin()+z);
            if(exponent(firstB,a)!=999)break;
        }
        V P,Q,D,b;
        for(int i=0;i<k;i++){
            int t=exponent(get(n+i),a);
            if(t==999)return false;
            D.push_back(t);
        }
        for(int i=0;i<n;i++){
            V w=get(i);
            int t=exponent(w,a);
            if(t!=999){P.push_back(t);continue;}
            if(b.empty())b=w;
            V product;
            for(auto it=b.rbegin();it!=b.rend();it++)product.push_back(-*it);
            for(int x:w){
                if(!product.empty()&&product.back()==-x)product.pop_back();
                else product.push_back(x);
            }
            t=exponent(product,a);
            if(t==999)return false;
            Q.push_back(t);
        }
        // Cache complete data, never a hash or a timed-out decision.
        static thread_local std::vector<V> known;
        V key={n,m,k,int(P.size())};
        for(auto u:{&P,&Q,&D}){
            std::sort(u->begin(),u->end());
            key.insert(key.end(),u->begin(),u->end());
        }
        if(std::find(known.begin(),known.end(),key)!=known.end())return true;
        if(!excludes(std::move(P),std::move(Q),std::move(D),m))return false;
        if(known.size()>=256)known.clear();
        known.push_back(std::move(key));
        return true;
    }
    static bool check(Engine& g,int n,int k,const int32_t* edges,int depth,int m){
        if(k<2||k>m||m-k>6||g.classify(n,k,edges,depth)!=0||g.rank!=2)return false;
        Engine::Basis b;
        g.saveBasis(b,true);
        return Cosets72().reject(b,m);
    }
};
}

