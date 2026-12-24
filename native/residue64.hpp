#pragma once
#include "tail.hpp"
#include "gaps65.hpp"
#include <memory>
namespace kap {
// Place actual columns in a fixed dense alphabet. A mask represents the
// unpaired monomials of alpha*beta after cancelling equal products in F2.
// Unresolved branches return false, including all exhausted budgets.
#include "closures65.hpp"
struct Residue64 {
 Gaps65 gap65; int root65=0,steps65=0; bool allowGaps65=false;
 Closures65 clos; bool allow65=false;
 using U=unsigned __int128;
 using Key=EquationCache::Key;
 static constexpr int maxLen=96;
 static int low(U u){
    const uint64_t l=uint64_t(u);
    return l?__builtin_ctzll(l):64+__builtin_ctzll(uint64_t(u>>64));
 }
 static U bit(int i){return U(1)<<i;}
 struct W{
    int32_t p[maxLen];int n,score;uint32_t hash;uint64_t code;
    Word word(){return {p,n};}
    bool eq(const W& w)const{return hash==w.hash&&n==w.n&&!std::memcmp(p,w.p,n*sizeof(*p));}
    bool product(Word a,Word b,bool inv=false){
        if(a.n+b.n>maxLen)return false;
        int l=a.n,r=0;
        while(l&&r<b.n&&(inv?-a[a.n-l]:a[l-1])==-b[r]){--l;++r;}
        n=l+b.n-r;score=-1;hash=n;
        if(inv){for(int i=0;i<l;++i)p[i]=-a[a.n-1-i];}
        else if(l)std::memcpy(p,a.p,l*sizeof(*p));
        if(b.n>r)std::memcpy(p+l,b.p+r,(b.n-r)*sizeof(*p));
        if(n<=31){
            code=1;
            for(int i=0;i<n;i++)code=code*4+(2*(std::abs(p[i])-1)+(p[i]<0));
            hash=uint32_t(code^(code>>32));
        }else{
            code=0;
            for(int i=0;i<n;++i)hash=hash*31+uint32_t(p[i]);
        }
        return true;
    }
 };
 W B[24],P[128];
 struct CacheLine {uint64_t a,b,u,v;};
 long long triedMemo=0,hitMemo=0;
 struct Matrix{uint64_t a,b,u,v,ban;};
 Matrix record[1<<16]{};
 CacheLine memo[1<<16]{};

 Engine::Basis rel;
 Charts::Prefix prefix;
 int n,m,r,budget;
 Word A[16];
 long long nodes=0,probes=0,hits=0,tried=0,folded=0,open=0,cuts=0;
 void toggle(U& mask,int i){
    for(auto u=mask;u;u&=u-1){
        int j=low(u);
        if(P[i].eq(P[j])){mask^=bit(j);++folded;return;}
    }
    mask|=bit(i);
 }
 static int pop(U m){return __builtin_popcountll(uint64_t(m))+__builtin_popcountll(uint64_t(m>>64));}

 struct Direct {uint64_t a,b,u;};
 Direct direct[65536]{};

 // One tag per live relator. A sibling at the same depth always
 // receives a fresh tag. An overwritten slot only loses a shortcut.
 uint64_t tags[128]{},stamp=0;
 // Interruptible only for a cooperative root attempt in a worker.
 // A cancelled proof has exactly the same standing as an exhausted budget.
 void* context=nullptr;
 bool (*poll)(void*)=nullptr;
 bool cancelled=false;
 bool ready(){
    if(!poll||poll(context))return true;
    cancelled=true;return false;
 }
 struct Rule{
    uint64_t tag;
    uint64_t code;
    uint32_t tail;
    uint8_t h,size;
 };
 // Pack the first letter into the low bits. Rules carry the
 // complete key, including a length marker above the last letter.
 static int dig(int x){return 2*(std::abs(x)-1)+(x<0);}
 static uint64_t pack(Word w){
    uint64_t a=0;
    for(int i=w.n-1;i>=0;i--)a=(a<<2)|dig(w[i]);
    return a;
 }
 static int index(uint64_t a){return (a*0x9e3779b97f4a7c15ull)>>48;}
 Rule rules[65536]{};
 unsigned lengths=0;
 void addRule(Word w,int depth){
    if(w.n>31||w.n<5)return;
    // Every cyclic reading of R or R^-1 yields R = UV. Replace
    // U by V^-1. More than half the letters makes this strictly shorter.
    const int k=w.n/2+1;
    lengths|=1u<<k;
    const int bits=2*w.n;
    const uint64_t top=uint64_t(1)<<(2*k),mask=(1ull<<bits)-1;
    auto put=[&](uint64_t a,uint64_t b){
        uint64_t code=top|(a&(top-1));
        rules[index(code)]={tags[depth],code,uint32_t(b),uint8_t(depth),uint8_t(w.n-k)};
    };
    uint64_t x=pack(w),y=0;
    for(int t:w)y=(y<<2)|(dig(t)^1);
    // Rotate each prefix forward, the corresponding inverse backward.
    // The complement has at most 15 letters in the low bits.
    uint64_t a=x,b=y;
    for(int j=0;j<w.n;++j){
        put(x,b);put(y,a);
        x=(x>>2)|((x&3)<<(bits-2));y=(y>>2)|((y&3)<<(bits-2));
        a=((a<<2)&mask)|(a>>(bits-2));b=((b<<2)&mask)|(b>>(bits-2));
    }
 }
 Word reduce(Word w,int32_t *dest){
    int32_t tmp[64];
    if(w.n>31)return w;
    if(!lengths)return w;
    int depth=rel.words.size();
    for(int attempt=0;attempt<6&&w.n>4;++attempt){
       uint64_t src=pack(w);
       for(unsigned t=lengths;t;t&=t-1){
         int k=__builtin_ctz(t);
         if(k>w.n)break;
         uint64_t a=src,top=1ull<<(2*k);
         for(int j=0;j<w.n;++j,a=(a>>2)|((a&3)<<(2*w.n-2))){
            uint64_t key=top|(a&(top-1));
            const auto &p=rules[index(key)];
            if(p.code!=key||p.h>=depth)continue;
            // Each depth is reused by sibling presentations. Check the
            // defining equation exactly before applying a cached rule.
            if(p.tag!=tags[p.h])continue;
            int n=0;
            auto emit=[&](int x){
                if(n&&tmp[n-1]==-x)--n;
                else tmp[n++]=x;
            };
            uint32_t tail=p.tail;
            for(int i=0;i<p.size;i++,tail>>=2)emit((1+int((tail>>1)&1))*(tail&1?-1:1));
            for(int i=k;i<w.n;i++)emit(w[i+j<w.n?i+j:i+j-w.n]);
            std::copy_n(tmp,n,dest);
            w=Engine::root({dest,n});
            goto again;
         }
       }
       break;
       again:;
    }
    return w;
 }
 static bool has(const Key &key,uint64_t u){
    return u&&(key.a==u||key.b==u||key.c==u||key.d==u||key.e==u||key.f==u);
 }


 // If the known column support is (1+t)C, replace alpha,beta by
 // alpha(1+t),C. Only literal free cancellations are counted in alpha(1+t).
 // This check is local to these supports and is never memoised.

 bool implied(W& lhs,W& rhs){
    if(lhs.eq(rhs))return true;
    int32_t buf[2*maxLen];Word v=difference(lhs,rhs,buf);
    for(int i=0;i<2;++i){
        if(!v.n)return true;
        auto id=EquationCache::normal(v);
        if(id)for(auto w:rel.words)if(id==EquationCache::normal(w))return true;
        if(!i)v=reduce(v,buf);
    }
    return false;
 }
 // Synthetic residual fixtures do not assert all omitted cells are
 // matched, hence this criterion is opt-in for real complete stars.
 bool completeSupport=false;
 bool evenBlocks(int k){
    if(k<2||(k&1))return false;
    for(int i=0;i<k;++i)for(int j=0;j<i;++j)if(implied(B[i],B[j]))return true;
    for(int j=1;j<k;j++){
        // t=B[j] B[0]^-1. Reversing all pairs allows this orientation.
        int32_t inv[maxLen];for(int i=0;i<B[0].n;i++)inv[i]=-B[0].p[B[0].n-1-i];
        W t;
        if(!t.product(B[j].word(),{inv,B[0].n})||!t.n)continue;
        int count=0;
        for(int p=0;p<n;p++){
            W x;if(!x.product(A[p],t.word()))continue;
            for(int q=0;q<n;q++)if(x.n==A[q].n&&!std::memcmp(x.p,A[q].p,x.n*sizeof(*x.p))){
               ++count;break;
            }
        }
        if(!count)continue;
        bool eligible=true;
        for(int v=2;v<=2*(n-count);v+=2)if(k/2>=Chains63::minimum(v))eligible=false;
        if(!eligible)continue;
        // Test a perfect matching of the paths of left t-shifts in B.
        unsigned adj[24]={};
        for(int p=0;p<k;p++){
            W x;if(!x.product(t.word(),B[p].word()))continue;
            for(int q=0;q<k;q++)if(q!=p&&implied(x,B[q])){
               adj[p]|=1u<<q;adj[q]|=1u<<p;break;
            }
        }
        unsigned set=(1u<<k)-1;
        while(set){
            unsigned pair=0;
            for(unsigned u=set;u;u&=u-1){
                int x=__builtin_ctz(u);unsigned y=set&adj[x];
                if(y&&!(y&(y-1))){pair=y|(1u<<x);break;}
            }
            if(!pair)break;
            set^=pair;
        }
        if(!set)return true;
    }
    return false;
 }
 long long fresh=0,shared=0,internal=0,wait=0,flush=0;
 static Word difference(W &a,W &b,int32_t* buf){
    int l=a.n,v=b.n;
    while(l&&v&&a.p[l-1]==b.p[v-1]){--l;--v;}
    for(int t=0;t<l;t++)buf[t]=a.p[t];
    for(int t=0;t<v;t++)buf[l+t]=-b.p[v-1-t];
    return Engine::root({buf,l+v});
 }
 struct Weight { uint64_t x,y; int64_t score; };
 std::unique_ptr<Weight[]> weights;
 int64_t pairCost(int i,int j){
    if(!weights)weights=std::make_unique<Weight[]>(16384);
    uint64_t x=P[i].code,y=P[j].code;
    auto& w=weights[(x*0x9e3779b97f4a7c15ull+y*0xbf58476d1ce4e5b9ull)>>50];
    if(x&&y&&w.x==x&&w.y==y)return w.score;
    const auto& u=P[i];const auto& v=P[j];
    int a=u.n,b=v.n;while(a&&b&&u.p[a-1]==v.p[b-1]){--a;--b;}
    int l=a+b;
    // Sum the squared lengths of A_q^-1 D and A_q^-1 D^-1 for D=X Y^-1.
    // These are estimates for ordering only. Never prune by this score.
    int64_t score=0;
    for(int q=0;q<n;q++){
       int z=0;
       while(z<l&&z<A[q].n&&A[q][z]==((z<a)?u.p[z]:-v.p[l-z-1]))++z;
       int64_t length=l+A[q].n-2*z;
       score+=length*length;
    }
    for(int p=0;p<n;p++){
       int z=0;
       while(z<l&&z<A[p].n&&A[p][z]==((z<b)?v.p[z]:-u.p[l-z-1]))++z;
       int64_t length=l+A[p].n-2*z;
       score+=length*length;
    }
    if(x&&y)w={x,y,score};
    return score;
 }
 template<class Prove, class Chart>
 bool explore(int k,U mask,Key key,bool valid,Chart& charts,EquationCache& cache,Prove& prove,U pending=0){
    if(--budget<0)return false;
    ++nodes;
    if(poll&&!(nodes&255)&&!ready())return false;
    if(!mask&&!pending){
        if(k<m&&(k<Chains63::minimum(n)||m-k<Chains63::minimum(n)))return true;
        if(completeSupport&&evenBlocks(k))return true;
        ++open;return false;
    }
    const bool mustOpen=!mask;
    U pool=mustOpen?pending:mask;
    // Minimise the sum of lengths of possible fresh columns.
    int i=-1;
    int64_t best=0;
    const bool weigh=n==8&&m==8&&!mustOpen&&pending&&!key.a;
    for(auto u=pool;u;u&=u-1){
        // A is constant and j is the permanent cell number of P[j].
        // Overwriting its product invalidates its local score.
        int j=low(u);
        int& score=P[j].score;
        if(score<0){
            score=0;
            for(int q=0;q<n;q++)if(q!=j%n){
                int z=0;
                while(z<std::min(A[q].n,P[j].n)&&P[j].p[z]==A[q][z])++z;
                score+=P[j].n+A[q].n-2*z;
            }
        }
        int64_t value=score;
        if(weigh){
            for(auto s=pending;s;s&=s-1)value+=128*pairCost(j,low(s));
        }
        if(i<0||value<best){i=j;best=value;}
    }
    if(mustOpen){pending^=bit(i);++flush;}
    else mask^=bit(i);
    int32_t buf[2*maxLen];
    bool impossible=false,forced=false;
    auto equivalent=[&](int a,int b){
        if(P[a].code&&P[b].code){
            uint64_t x=std::max(P[a].code,P[b].code),y=std::min(P[a].code,P[b].code);
            auto &d=direct[(x*0x9e3779b97f4a7c15ull+y*0xbf58476d1ce4e5b9ull)>>48];
            if(d.a!=x||d.b!=y)d={x,y,EquationCache::normal(difference(P[a],P[b],buf))};
            return has(key,d.u);
        }
        return false;
    };
    // The F2 residual admits any pairing. In particular we may remove
    // equal old cells before considering other matches, keeping all
    // reserved partners (their columns are still unknown) untouched.
    if(key.a&&!mustOpen&&r==2){
        for(auto u=mask;u;u&=u-1){
            int j=low(u);
            if(!equivalent(i,j))continue;
            if(i%n==j%n||i/n==j/n)return true;
            return explore(k,mask^bit(j),key,valid,charts,cache,prove,pending);
        }
    }
    // Every nonempty normal form has a sentinel at bit 2*length.
    // Avoid canonicalization if no inherited word has this length.
    unsigned known=0;
    for(uint64_t u:{key.a,key.b,key.c,key.d,key.e,key.f}){
        if(!u)break;
        known|=1u<<((63-__builtin_clzll(u))/2);
    }
    auto branch=[&](W *x,W *y,int q,int p,U next,U rest){
        impossible=true;
        CacheLine *slot=nullptr,word{};
        if(q<0&&x&&r==2&&valid&&!key.c&&x->code&&y->code){
            ++triedMemo;
            uint64_t a=std::max(x->code,y->code),b=std::min(x->code,y->code);
            slot=&memo[(a*0x9e3779b97f4a7c15ull+b*0xbf58476d1ce4e5b9ull+key.a*0x94d049bb133111ebull+key.b*0x381fc257ba53a721ull)>>48];
            if(slot->a==a&&slot->b==b&&slot->u==key.a&&slot->v==key.b){++hitMemo;return true;}
            word={a,b,key.a,key.b};
        }
        Word w=x?difference(*x,*y,buf):Word{};
        auto newKey=key;bool ok=valid;
        // A cyclic shift or inverse of an inherited relator holds already.
        // Consume the same pair and open the same column, but do not
        // strengthen the presentation or spend another proof on it.
        if(w.n&&key.a&&r==2){
            if(w.n>4)w=reduce(w,buf);
            if(w.n<=31&&(known&(1u<<w.n))&&has(key,EquationCache::normal(w)))w={};
        }
        if(w.n){
            if(r==2&&charts.reject(rel,w,&prefix)){if(slot)*slot=word;return true;}
            ok=valid&&EquationCache::extend(newKey,w,r);
            int hit=ok?cache.lookup(newKey):-1;
            if(hit>=0)++hits;
            if(hit>0){if(slot)*slot=word;return true;}
            if(hit<0){
                if(w.n<=31&&(clos.lengths&(1u<<w.n))&&clos.reject(ok?
                      key.a^key.b^key.c^key.d^key.e^key.f^newKey.a^newKey.b^newKey.c^newKey.d^newKey.e^newKey.f:
                      EquationCache::normal(w))){if(slot)*slot=word;return true;}
                if(ok&&cache.subset(newKey))return true;
                ++probes;
                if(poll&&!(probes&127)&&!ready())return false;
                bool bad=prove(rel,w,ok?&newKey:nullptr);
                if(ok)cache.save(newKey,bad);
                if(bad){if(slot)*slot=word;return true;}
            }
        }
        impossible=false;
        if(q<0&&!w.n)forced=true;
        if(q>=0){
            ++fresh;
            if(gap65.active&&gap65.advance(k,B[k].code)){++steps65;return true;}
            for(int j=0;j<n;j++)if(j!=q&&j!=p){
                int x=k*n+j;
                if(!P[x].product(A[j],B[k].word()))return false;
                toggle(next,x);
            }
        }
        auto prior=lengths;
        if(w.n){
            int depth=int(rel.words.size());
            if(depth>=128)return false;
            tags[depth]=++stamp;
            addRule(w,depth);
            rel.words.push_back(w);
        }
        bool done=explore(k+(q>=0),next,newKey,ok,charts,cache,prove,rest);
        if(w.n){lengths=prior;rel.words.pop_back();prefix.rewind(int(rel.words.size()));}
        return done;
    };
    if(!mustOpen)for(auto u=mask;u;u&=u-1){
        int j=low(u);
        if(i%n==j%n||i/n==j/n)continue;
        if(--budget<0)return false;
        ++internal;
        if(!branch(&P[i],&P[j],-1,-1,mask^bit(j),pending))return false;
        if(forced)return true;
    }
    if(k==m)return true;
    if(!mustOpen&&pop(pending)<m-k){
       ++wait;
       if(!explore(k,mask,key,valid,charts,cache,prove,pending|bit(i)))return false;
    }
    if(!mustOpen&&!pending)return true;
    if(mustOpen){
        for(int q=0;q<n;q++)if(q!=i%n){
            if(!B[k].product(A[q],P[i].word(),true))return false;
            int j=0;while(j<k&&!B[k].eq(B[j]))++j;
            if(j==k&&!branch(nullptr,nullptr,q,-1,mask,pending))return false;
        }
        return true;
    }

    for(auto u=pending;u;u&=u-1){
        int j=low(u);
        Matrix saved{};
        Matrix* slot=nullptr;
        if(r==2&&valid&&!key.c&&P[i].code&&P[j].code){
            uint64_t a=P[i].code,b=P[j].code;
            slot=&record[(a*0x9e3779b97f4a7c15ull+b*0xbf58476d1ce4e5b9ull+key.a*0x94d049bb133111ebull+key.b*0x381fc257ba53a721ull)>>48];
            saved={a,b,key.a,key.b,0};
            if(slot->a==a&&slot->b==b&&slot->u==key.a&&slot->v==key.b)saved.ban=slot->ban;
        }
        // For this pending cell j the second candidate column
        // depends on p only. Its comparison set excludes B[k].
        W second[8];unsigned prepared=0,distinct=0;
        for(int q=0;q<n;q++)if(q!=i%n){
            unsigned picks=((1u<<n)-1)&~(1u<<q)&~(1u<<(j%n))&~(saved.ban>>(q*8));
            if(!picks)continue;
            if(!B[k].product(A[q],P[i].word(),true))return false;
            int d=0;while(d<k&&!B[k].eq(B[d]))++d;
            if(d<k)continue;
            for(;picks;picks&=picks-1){
                int p=__builtin_ctz(picks);
                if(--budget<0)return false;
                ++shared;
                W &h=second[p];
                if(!(prepared&(1u<<p))){
                    if(!h.product(A[p],P[j].word(),true))return false;
                    int t=0;while(t<k&&!h.eq(B[t]))++t;
                    if(t==k)distinct|=1u<<p;
                    prepared|=1u<<p;
                }
                if(!(distinct&(1u<<p)))continue;
                if(!branch(&B[k],&h,q,p,mask,pending^bit(j)))return false;
                if(impossible)saved.ban|=uint64_t(1)<<(q*8+p);
            }
        }
        if(slot)*slot=saved;
    }
    return true;
 }
 template<class Prove, class Chart>
 bool reject(const Engine::Basis& base,int rows,int width,int active,const MapState& state,
        Chart& charts,EquationCache& cache,int credit,Prove prove){
    if(rows<3||rows>8||width>24||rows*width>128||active<1||active>width||base.n!=rows||base.k!=active||
       base.r!=2||base.words.size()<size_t(rows+active))return false;
    // A changed basis invalidates the association between q,p and the
    // left factors, even if the coded residuals coincidentally match.
    if(tried)return false;
    n=rows;m=width;r=base.r;budget=credit;
    for(int i=0;i<n;++i){
        A[i]=base.words[i];
    }

    ++tried;if(completeSupport&&r==2&&allow65)clos.init(A,n,m);
    U mask=0;
    for(int j=0;j<active;++j){
        if(!B[j].product({},base.words[n+j]))return false;
        for(int i=0;i<n;++i){
            int x=j*n+i;
            if(state.target[x]>=0)continue;
            if(!P[x].product(A[i],B[j].word()))return false;
            toggle(mask,x);
        }
    }
    if(allowGaps65&&completeSupport&&r==2&&gap65.prepare(base.words.data(),n,base.words.data()+n,active,m)){
        ++root65;++cuts;return true;
    }
    rel.n=rel.k=0;rel.r=r;
    rel.words.assign(base.words.begin()+n+active,base.words.end());
    prefix.rewind(0);
    for(auto w:rel.words)if(w.n>=5&&w.n<=31)lengths|=1u<<(w.n/2+1);
    Key key{};bool valid=true;
    for(auto w:rel.words)if(!EquationCache::extend(key,w,r)){valid=false;break;}
    if(explore(active,mask,key,valid,charts,cache,prove)){++cuts;return true;}
    return false;
 }
};
}
