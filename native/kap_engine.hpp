#pragma once
#include <algorithm>
#include <array>
#include "prepair.hpp"
#include "tail_cosets.hpp"
#include "basis_moves.hpp"
#include "collect.hpp"
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <memory>
#include <vector>

// The traversal order and tie breaks below are part of the memo key.
namespace kap {
struct Word {
    const int32_t *p;
    int n;
    int size() const { return n; }
    const int32_t* begin() const { return p; }
    const int32_t* end() const { return p+n; }
    int operator[](int i) const { return p[i]; }
};

class Engine {
    struct Overflow {};
    static constexpr int limit=1<<18;
    std::unique_ptr<int32_t[]> arena{new int32_t[limit]};
    int capacity=limit,top=0,start=0;
    std::vector<Word> A,B;
    std::vector<int> count,renumber,pending;
    static constexpr int MaxDimension=4096;
    static constexpr int MaxDepth=65536;

    void begin() { start=top; }
    void push(int x) {
        if(top>start && arena[top-1]==-x) { --top; return; }
        if(top==capacity) throw Overflow{};
        arena[top++]=x;
    }
    void concat(Word w) { for(int x:w) push(x); }
    void inverse(Word w) { for(int i=w.n;i;) push(-w[--i]); }
    Word end() const { return {arena.get()+start,top-start}; }
    Word letter(int i) { begin(); push(i); return end(); }
    static Word primitive(Word w) {
        while(w.n>=2 && w[0]==-w[w.n-1]) { ++w.p; w.n-=2; }
#if defined(__GNUC__) || defined(__clang__)
        if(unsigned(w.n)<=64){
            for(uint32_t bits=periods64.bits[w.n];bits;bits&=bits-1){
                int p=1+__builtin_ctz(bits);
                if(w[p]!=w[0])continue;
                int i=p+1;
                while(i<w.n && w[i]==w[i-p]) ++i;
                if(i==w.n){w.n=p;break;}
            }
            return w;
        }
#endif
        for(int p=1;p*2<=w.n;p++) {
            if(w[p]!=w[0] || w.n%p) continue;
            int i=p+1;
            while(i<w.n && w[i]==w[i-p]) ++i;
            if(i==w.n) { w.n=p; break; }
        }
        return w;
    }
    static bool duplicates(const std::vector<Word>& words) {
        // Equality always gets a complete letter comparison. The table
        // merely limits comparisons to equal endpoint/length hashes.
        if(words.size()>=16&&words.size()<=512){
            int16_t head[256],next[512];
            std::fill_n(head,256,-1);
            for(int i=0;i<int(words.size());++i){
                Word w=words[i];
                unsigned h=w.n?uint32_t(w.n)*47u+uint32_t(w[0])*29u+uint32_t(w[w.n-1])*6u:0u;
                h&=255u;
                for(int j=head[h];j>=0;j=next[j]){
                    Word v=words[j];
                    if(v.n==w.n&&(!w.n||!std::memcmp(v.p,w.p,w.n*sizeof(*w.p))))return true;
                }
                next[i]=head[h];head[h]=int16_t(i);
            }
            return false;
        }
        for(int i=1;i<(int)words.size();i++) {
            Word w=words[i];
            for(int j=0;j<i;j++)
                if(w.n==words[j].n && (!w.n || (w[0]==words[j][0] &&
                    !std::memcmp(w.p,words[j].p,w.n*sizeof(*w.p))))) return true;
        }
        return false;
    }
    static int step(int h,int d,int n) {
        h+=d;
        return h==n ? 0 : h<0 ? n-1 : h;
    }
    // Position, relator, orientation, rotation in precisely that order.
    Word shorten(Word w,const Word *rels,int nr,bool cyclic) {
    restart:
        for(int i=0;i<w.n;i++) for(int r=0;r<nr;r++) {
            Word v=rels[r];
            int k=v.n/2+1;
            if(k>(cyclic?w.n:w.n-i)) continue;
            for(int d:{1,-1}) for(int h=d==1?0:v.n-1;h>=0 && h<v.n;h+=d) {
                if(d*v[h]!=w[i]) continue;
                int p=h,j=i,t=1;
                for(;t<k;t++) {
                    p=step(p,d,v.n); j=step(j,1,w.n);
                    if(d*v[p]!=w[j]) break;
                }
                if(t!=k) continue;
                begin();
                if(!cyclic) for(int b=0;b<i;b++) push(w[b]);
                p=h;
                for(t=k;t<v.n;t++) {
                    p=step(p,-d,v.n); push(-d*v[p]);
                }
                for(t=i+k;t<(cyclic?w.n+i:w.n);t++) push(w[t<w.n?t:t-w.n]);
                w=cyclic?primitive(end()):end();
                goto restart;
            }
        }
        return w;
    }
    Word substitute(Word w,int g,Word z,Word v,bool rel=false) {
        int i=0;
        while(i<w.n && w[i]!=g && w[i]!=-g) ++i;
        if(i==w.n) return w;
        begin();
        for(int j=0;j<i;j++) push(w[j]);
        for(;i<w.n;i++) {
            if(w[i]==g) concat(z);
            else if(w[i]==-g) concat(v);
            else push(w[i]);
        }
        return rel?primitive(end()):end();
    }
    // Avoid rescanning every unchanged pair on every shortening restart.
    // Words are immutable. Replacing j only invalidates row and column j.
    struct Misses {
        uint64_t row[64];
        int n;
        explicit Misses(size_t count):n(count<=64?int(count):0) {
            std::fill_n(row,n,0);
        }
        bool known(int i,int j) const { return n && ((row[i]>>j)&1); }
        void remember(int i,int j) { if(n) row[i]|=uint64_t(1)<<j; }
        void replace(int j,bool erased) {
            if(!n) return;
            uint64_t bit=uint64_t(1)<<j;
            if(erased) {
                --n;
                for(int i=0;i<n;i++) {
                    uint64_t r=row[i+(i>=j)];
                    row[i]=(r&(bit-1)) | ((r>>1)&~(bit-1));
                }
            } else {
                row[j]=0;
                for(int i=0;i<n;i++) row[i]&=~bit;
            }
        }
        void reset(size_t count) {
            n=count<=64?int(count):0;
            std::fill_n(row,n,0);
        }
    };
    // If more than half of a cyclic word matches, the first q letters
    // must match as well. This rolling filter checks a necessary condition
    // only; all surviving pairs still use the ordered exact rewrite.
    struct Filter {
        uint16_t stamp[1024]={};
        uint16_t serial=0;
        Word base={};
        int q;
        uint32_t mask;
        static uint32_t index(uint32_t x) { return (x*0x9e3779b9u)>>22; }
        static uint32_t digit(int x) { return uint32_t(x)&15u; }
        void setup(Word a) {
            base=a;
            if(++serial==0) {
                std::fill_n(stamp,1024,0);
                ++serial;
            }
            q=std::min(8,a.n/2+1);
            mask=0xffffffffu>>(32-4*q);
            uint32_t x=0,y=0;
            for(int i=0;i<a.n+q-1;i++) {
                int j=i<a.n?i:i-a.n;
                x=((x<<4)|digit(a[j]))&mask;
                y=((y<<4)|digit(-a[a.n-j-1]))&mask;
                if(i>=q-1) stamp[index(x)]=stamp[index(y)]=serial;
            }
        }
        bool possible(Word a,Word b) {
            if(a.n<6) return true;
            if(a.p!=base.p || a.n!=base.n) setup(a);
            uint32_t x=0;
            for(int i=0;i<q-1;i++) x=(x<<4)|digit(b[i]);
            for(int i=q-1;i<b.n+q-1;i++) {
                x=((x<<4)|digit(b[i<b.n?i:i-b.n]))&mask;
                if(stamp[index(x)]==serial) return true;
            }
            return false;
        }
    };
    Filter filter;
    // Hash cyclic subwords of length floor(|a|/2)+1. Every match
    // still requires an exact letter check. Code order enumerates all
    // forward rotations, then all rotations of the reversed inverse.
    struct MatchIndex {
        static constexpr int Max=8192, Slots=2048;
        static constexpr uint32_t P=0x9e3779b1u;
        uint16_t stamp[Slots]{},head[Slots],next[2*Max],epoch=0;
        uint32_t key[2*Max],power;
        Word base{};
        static unsigned bucket(uint32_t x){return x>>21;}
        void insert(uint32_t x,int pos){
            const auto h=bucket(x);
            key[pos]=x;
            next[pos]=stamp[h]==epoch?head[h]:2*Max;
            stamp[h]=epoch;head[h]=uint16_t(pos);
        }
        void setup(Word a){
            if(++epoch==0){std::fill_n(stamp,Slots,0);epoch=1;}
            base=a;
            const int n=a.n,k=n/2+1;
            uint32_t f=0,r=0;
            power=1;
            for(int j=k-2;j>=0;--j){
                f=f*P+uint32_t(a[j]);
                r=r*P-uint32_t(a[n-1-j]);
                power*=P;
            }
            // Prepend rather than append, so the list is ascending
            // within each orientation. Insert the inverse rotations first.
            for(int i=n-1,j=k-2;i>=0;--i){
                if(j<0)j=n-1;
                r=r*P-uint32_t(a[n-1-i]);
                insert(r,n+i);
                r+=uint32_t(a[n-1-j])*power;
                --j;
            }
            for(int i=n-1,j=k-2;i>=0;--i){
                if(j<0)j=n-1;
                f=f*P+uint32_t(a[i]);
                insert(f,i);
                f-=uint32_t(a[j])*power;
                --j;
            }
        }
        template<bool ruleFirst>
        bool match(Word a,Word b,int& d,int& h,int& at){
            if(base.p!=a.p||base.n!=a.n)setup(a);
            const int n=a.n,k=n/2+1,m=b.n;
            uint32_t v=0;
            for(int j=k-2;j>=0;--j)v=v*P+uint32_t(b[j]);
            int best=2*n;
            for(int l=m-1,j=k-2;l>=0;--l){
                if(j<0)j=m-1;
                v=v*P+uint32_t(b[l]);
                const auto bucketId=bucket(v);
                if(stamp[bucketId]==epoch) {
                    for(int t=head[bucketId];t<2*n;t=next[t]){
                        if(ruleFirst&&t>best)break;
                        if(key[t]!=v)continue;
                        const int dir=t<n?1:-1,offset=t<n?t:2*n-1-t;
                        int pos=offset,q=l,matched=0;
                        while(matched<k&&dir*a[pos]==b[q]){
                            ++matched;
                            pos=step(pos,dir,n);q=step(q,1,m);
                        }
                        if(matched==k){
                            d=dir;h=offset;at=l;best=t;
                            break;
                        }
                    }
                }
                v-=uint32_t(b[j])*power;
                --j;
            }
            return best!=2*n;
        }
    };
    MatchIndex index;
    // Linear coordinates require position/relator/orientation/rotation order.
    // Pool all relators into the same short prefix index, preserving that
    // order by building its linked lists backwards. Hashes may collide.
    struct LinearIndex {
        static constexpr int Max=8192, Slots=2048;
        struct Item { uint16_t link,rel,code; };
        uint16_t stamp[Slots]{},head[Slots],epoch=0;
        Item items[Max*2];
        int q;
        uint32_t mask;
        static uint32_t digit(int x){return uint32_t(x)&15u;}
        static uint32_t bucket(uint32_t x){return (x*0x9e3779b9u)>>21;}
        void insert(uint32_t x,int pos,int rel,int code){
            const auto h=bucket(x);
            const int to=stamp[h]==epoch?head[h]:2*Max;
            items[pos]={uint16_t(to),uint16_t(rel),uint16_t(code)};
            stamp[h]=epoch;head[h]=uint16_t(pos);
        }
        void setup(const std::vector<Word>& rels,int minimum){
            if(++epoch==0){std::fill_n(stamp,Slots,0);epoch=1;}
            q=std::min(minimum,8);
            mask=0xffffffffu>>(32-4*q);
            int pos=0;
            for(int j=int(rels.size())-1;j>=0;--j){
                Word a=rels[j];int n=a.n;
                uint32_t f=0,r=0;
                for(int i=q-2;i>=0;--i){
                    f=(f<<4)|digit(a[i]);
                    r=(r<<4)|digit(-a[n-1-i]);
                }
                for(int i=n-1;i>=0;--i){
                    r=((r<<4)|digit(-a[n-1-i]))&mask;
                    insert(r,pos++,j,n+i);
                }
                for(int i=n-1;i>=0;--i){
                    f=((f<<4)|digit(a[i]))&mask;
                    insert(f,pos++,j,i);
                }
            }
        }
    };
    LinearIndex linear;
    Word linearWord(Word w){
    restart:
        const int q=linear.q;
        if(w.n<q)return w;
        uint32_t x=0;
        for(int i=q-1;i>=0;--i)x=(x<<4)|linear.digit(w[i]);
        for(int i=0;;++i){
            const int h=linear.bucket(x);
            if(linear.stamp[h]==linear.epoch)
                for(int at=linear.head[h];at<LinearIndex::Max*2;){
                    const auto entry=linear.items[at];
                    at=entry.link;
                    Word a=R[entry.rel];
                    const int n=a.n,k=n/2+1;
                    if(i+k>w.n)continue;
                    const int d=entry.code<n?1:-1,p=entry.code<n?entry.code:2*n-1-entry.code;
                    int u=p,t=0;
                    while(t<k&&w[i+t]==d*a[u]){++t;u=step(u,d,n);}
                    if(t!=k)continue;
                    begin();
                    for(int j=0;j<i;++j)push(w[j]);
                    u=p;
                    for(;t<n;++t){u=step(u,-d,n);push(-d*a[u]);}
                    for(int j=i+k;j<w.n;++j)push(w[j]);
                    w=end();
                    goto restart;
                }
            if(i+q==w.n)break;
            x=(x>>4)|(linear.digit(w[i+q])<<(4*(q-1)));
        }
        return w;
    }


    static constexpr int minIndex=5;
    static bool indexed(Word a){return a.n>=minIndex&&a.n<=MatchIndex::Max;}
    Word reduceAt(Word a,Word b,int d,int h,int pos,bool extend){
        int k=a.n/2+1;
        if(extend){
            int p=h+d*k,q=pos+k;
            if(p>=a.n)p-=a.n;
            if(p<0)p+=a.n;
            if(q>=b.n)q-=b.n;
            while(k<a.n&&d*a[p]==b[q]){
                ++k;p=step(p,d,a.n);q=step(q,1,b.n);
            }
        }
        begin();
        for(int i=k;i<a.n;i++){h=step(h,-d,a.n);push(-d*a[h]);}
        for(int i=pos+k;i<pos+b.n;i++)push(b[i<b.n?i:i-b.n]);
        return primitive(end());
    }


    // Save the initial elimination steps of a connected parent before its
    // first Dehn step. An appended relator wins only on strict improvement.
    static constexpr int PN=12,PK=20,PD=48,PW=4096;
    struct Stage {
        int arity,cost,g;
        Word z,v,rows[PN],columns[PK],relations[PD];
        uint32_t live;
    };
    struct Prefix {
        int n=0,k;
        int32_t key[4*PD];
        int used;
        Stage stages[PN];
        std::unique_ptr<int32_t[]> storage{new int32_t[PW]};
    };
    std::array<std::unique_ptr<Prefix>,PD+1> parents;
    void save(Prefix& c,int cost,int g=0,Word z={},Word v={}) {
        auto& s=c.stages[c.used++];
        s.cost=cost; s.g=g; s.z=z; s.v=v; s.arity=int(R.size());
        s.live=0;
        for(int i=1;i<c.n;i++) if(renumber[i]) s.live|=1u<<i;
        std::copy(A.begin(),A.end(),s.rows);
        std::copy(B.begin(),B.end(),s.columns);
        std::copy(R.begin(),R.end(),s.relations);
    }
    bool build(Prefix& c,int n,const int32_t* edges,int depth) {
        c.n=0;
        int k=1;
        uint32_t mask=1;
        for(int i=0;i<depth;i++) {
            auto e=edges+4*i;
            if((unsigned)e[0]>=PK || (unsigned)e[1]>=PK ||
               (unsigned)e[2]>=(unsigned)n || (unsigned)e[3]>=(unsigned)n) return false;
            uint32_t incident=(1u<<e[0])|(1u<<e[1]);
            if(!(mask&incident)) return false;
            mask|=incident;
            k=std::max(k,1+std::max(e[0],e[1]));
        }
        if(mask!=(1u<<k)-1) return false;
        c.n=n; c.k=k; c.used=0;
        std::copy_n(edges,4*depth,c.key);
        arena.swap(c.storage); capacity=PW; top=0;
        try {
            A.resize(n); B.assign(k,Word{}); R.clear(); renumber.assign(n,1);
            A[0]=B[0]={arena.get(),0};
            for(int i=1;i<n;i++) A[i]=letter(i);
            for(int i=0;i<depth;i++) visit(edges+4*i);
            if(eliminate(&c)) c.n=0;
        } catch(...) { c.n=0; }
        arena.swap(c.storage); capacity=limit; top=0;
        return c.n!=0;
    }
    static bool singleton(Word w) {
        uint32_t once=0,seen=0;
        for(int x:w) {
            uint32_t bit=1u<<std::abs(x);
            once=(once|bit)&~(seen&bit);
            seen|=bit;
        }
        return once!=0;
    }
    bool replay(int n,int k,const int32_t* edges,int depth) {
        auto& ptr=parents[depth];
        if(!ptr) ptr.reset(new Prefix);
        Prefix& c=*ptr;
        if(c.n!=n || std::memcmp(edges,c.key,4*depth*sizeof(*edges))) {
            if(!build(c,n,edges,depth)) return false;
        }
        const int32_t* e=edges+4*depth;
        int u=e[0],v=e[1],p=e[2],q=e[3];
        if((unsigned)u>=(unsigned)k || (unsigned)v>=(unsigned)k ||
           (unsigned)p>=(unsigned)n || (unsigned)q>=(unsigned)n) return false;
        if(k<c.k || k>c.k+1) return false;
        if(u>=c.k) { std::swap(u,v); std::swap(p,q); }
        if(u>=c.k || (k>c.k && v<c.k)) return false;
        const bool extra=v<c.k;
        top=0;
        Stage* s=c.stages;
        Word w{};
        if(extra) {
            begin();
            if(q) push(-q);
            if(p) push(p);
            concat(s->columns[u]);
            inverse(s->columns[v]);
            w=primitive(end());
            while(s->g && w.n) {
                if(w.n<s->cost && singleton(w)) break;
                w=substitute(w,s->g,s->z,s->v,true);
                ++s;
            }
        }
        if(!w.n) s=c.stages+c.used-1;
        A.assign(s->rows,s->rows+n);
        B.assign(s->columns,s->columns+c.k);
        R.assign(s->relations,s->relations+s->arity);
        renumber.resize(n);
        for(int i=1;i<n;i++) renumber[i]=(s->live>>i)&1;
        if(extra) {
            if(w.n) R.push_back(w);
        } else {
            // Column coordinates use free reduction without taking roots.
            begin(); inverse(A[q]); concat(A[p]); concat(B[u]);
            B.push_back(end());
        }
        return true;
    }
    // With two surviving generators, eliminating one gives a single
    // generator. Each nonzero exponent relation takes primitive root ±1
    // and forces a collision. Otherwise compare exponent sums directly.
    int cyclic(Word w,int id) const {
        int exponent=0,sign=0;
        for(int x:w) {
            if(std::abs(x)==id) sign=x>0?1:-1;
            else exponent+=x>0?1:-1;
        }
        int replacement=-sign*exponent;
        auto value=[&](Word u) {
            int sum=0;
            for(int x:u) sum+=(x>0?1:-1)*(std::abs(x)==id?replacement:1);
            return sum;
        };
        for(Word r:R) if(value(r)) return 1;
        auto distinct=[&](const std::vector<Word>& words) {
            int sums[PK];
            for(int i=0;i<int(words.size());i++) {
                int x=value(words[i]);
                for(int j=0;j<i;j++) if(x==sums[j]) return false;
                sums[i]=x;
            }
            return true;
        };
        return distinct(A)&&distinct(B)?2:1;
    }
    static int sole(Word w) {
        uint32_t once=0,seen=0;
        for(int x:w) {
            uint32_t bit=1u<<std::abs(x);
            once=(once|bit)&~(seen&bit);
            seen|=bit;
        }
        if(!once) return 0;
        int id=1;
        while(!(once&(1u<<id))) ++id;
        return id;
    }
    template<class Move>
    void replaceBasis(const BasisMoves::Alphabet& d,const Move& step){
        auto emit=[&](int x){push(x);};
        auto image=[&](Word w){
            begin();
            for(int x:w)step.write(d,x,emit);
            return end();
        };
        for(auto& w:A)w=image(w);
        for(auto& w:B)w=image(w);
        for(auto& w:R){
            w=primitive(image(w));
            // An automorphism cannot kill a nonempty reduced word.
            // If we cannot represent the image, replay in the old basis.
            if(!w.n)throw Overflow{};
        }
        reduced=true;
    }
    template<bool Grouped=false>
    int eliminate(Prefix* prefix=nullptr,BasisMoves* moves=nullptr,int balance=0,bool inherited=false) {
        int budget=4;
        BasisMoves::Bridge bridge;
        auto shrink=[&](const BasisMoves::Alphabet& d){
            if(!budget)return false;
            auto step=BasisMoves::shorten(d,A,B,R);
            if(!step.gain)return false;
            --budget;
            replaceBasis(d,step);
            ++moves->reductions;
            return true;
        };
        filter.base={};index.base={};
        Misses misses(R.size());
        // The connected parent's relators have already been pairwise
        // shortened. Preserve only unchanged pairs, never an old result
        // involving the newly appended equation.
        if(inherited&&misses.n>1){
            auto old=(uint64_t(1)<<(misses.n-1))-1;
            std::fill_n(misses.row,misses.n-1,old);
        }
        count.resize(A.size());
        for(;;) {
            int best=limit+1,id=bridge.pivot,at=bridge.rel;
            bool transformed=at>=0;
            bridge={};
            if(!transformed)for(int j=0;j<(int)R.size();j++) {
                Word w=R[j];
                if(w.n>=best) continue;
                if(A.size()<=32) {
                    int a=sole(w);
                    if(a) { best=w.n; id=a; at=j; }
                    continue;
                }
                std::fill(count.begin(),count.end(),0);
                for(int x:w) ++count[std::abs(x)];
                for(int a=1;a<(int)A.size();a++) if(count[a]==1) {
                    best=w.n; id=a; at=j; break;
                }
            }
            if(at>=0) {
                Word w=R[at];
                // In the original basis such an equality identifies rows.
                // With two arbitrary generators it leaves a cyclic subgroup.
                // Immediately after the three-letter change the pivot MUST
                // be eliminated explicitly before using either shortcut.
                if(!transformed&&(w.n==1 || (w.n==2 && (w[0]<0)!=(w[1]<0))))return true;

                if(!Grouped && !prefix && A.size()<=PN && B.size()<=PK && w.n<=512) {
                    int alive=0;
                    for(int i=1;i<int(A.size());i++) alive+=renumber[i]!=0;
                    if(alive==2) return cyclic(w,id);
                }
                // Prefer a cheap Tietze pivot over replacing a letter
                // occurring in many coordinates or in a defining rule.
                if(!transformed&&A.size()<=size_t(balance)&&A.size()<=128&&w.n>2){
                    // Frequencies in the equation and in the full
                    // support must use the same (possibly sparse) names.
                    int occ[128]={};
                    for(int t:w)++occ[std::abs(t)];
                    {
                        int freq[128]={};
                        for(Word v:A)for(int t:v)++freq[std::abs(t)];
                        for(Word v:B)for(int t:v)++freq[std::abs(t)];
                        for(Word v:R)for(int t:v)freq[std::abs(t)]+=4;
                        for(int t:w)if(occ[std::abs(t)]==1){
                            if(freq[std::abs(t)]<freq[id])id=std::abs(t);
                        }
                        // Keep the exact equation rather than expanding it.
                        // finish() numbers all remaining generators as usual.
                        if((int64_t(w.n)-2)*(freq[id]-4)>128)return 0;
                    }
                }
                int h=0;
                while(std::abs(w[h])!=id) ++h;
                int g=w[h];
                begin();
                for(int i=h+1;i<w.n;i++) push(w[i]);
                for(int i=0;i<h;i++) push(w[i]);
                Word v=end();
                begin(); inverse(v);
                Word z=end();
                if(prefix) save(*prefix,best,g,z,v);
                renumber[id]=0;
                for(auto& a:A) a=substitute(a,g,z,v);
                for(auto& b:B) b=substitute(b,g,z,v);
                int n=0;
                const bool keep=inherited&&misses.n&&at==misses.n-1;
                uint64_t unchanged=0;
                for(int j=0;j<(int)R.size();j++) if(j!=at) {
                    Word u=substitute(R[j],g,z,v,true);
                    if(keep&&u.p==R[j].p)unchanged|=uint64_t(1)<<n;
                    if(u.n) R[n++]=u;
                }
                R.resize(n);
                misses.reset(R.size());
                if(keep)for(int j=0;j<n;++j)if((unchanged>>j)&1)misses.row[j]=unchanged;
                inherited=false;
                if(R.empty()) {
                    if(prefix)save(*prefix,0);
                    if(moves&&budget){
                        BasisMoves::Alphabet d(renumber);
                        while(shrink(d)){}
                    }
                    break;
                }
                continue;
            }
            if(prefix) {
                save(*prefix,0);
                return false;
            }
            inherited=false;
            bool changed=false;
            for(int i=0;i<(int)R.size() && !changed;i++)
                for(int j=0;j<(int)R.size();j++) if(i!=j && R[i].n<=R[j].n) {
                    if(misses.known(i,j)) continue;
                    if(!indexed(R[i])&&!filter.possible(R[i],R[j])) {
                        misses.remember(i,j);
                        continue;
                    }
                    Word w=R[j];
                    if(indexed(R[i])){
                        int d,h,pos;
                        while(w.n>=R[i].n/2+1&&index.match<false>(R[i],w,d,h,pos))
                            w=reduceAt(R[i],w,d,h,pos,false);
                    }else w=shorten(w,&R[i],1,true);
                    if(w.n<R[j].n) {
                        misses.replace(j,!w.n);
                        if(w.n) R[j]=w;
                        else R.erase(R.begin()+j);
                        changed=true;
                        break;
                    }
                    misses.remember(i,j);
                }
            if(changed)continue;
            if(!moves)break;
            BasisMoves::Alphabet d(renumber);
            if(d.rank==3){
                bridge=BasisMoves::findBridge(d,R);
                if(bridge.rel<0)break;
                replaceBasis(d,bridge);
                Word eq=R[bridge.rel];
                if(std::count_if(eq.begin(),eq.end(),[&](int x){
                    return std::abs(x)==bridge.pivot;
                })!=1)throw Overflow{};
                ++moves->bridges;
            }else if(!shrink(d))break;
            misses.reset(R.size());
        }
        if(!R.empty()) {
            if(duplicates(A)||(Grouped?repeatedColumns():duplicates(B))) return true;
            int minimum=limit;
            for(Word r:R) minimum=std::min(minimum,r.n/2+1);
            // The synthetic coordinates of impose() are just the identity
            // and the surviving markers. No Dehn rule fits this support.
            if(B.empty()&&std::none_of(A.begin(),A.end(),[&](Word w){return w.n>=minimum;}))return false;
            int total=0;
            for(Word r:R) total+=r.n;
            if(total>=8 && total<=LinearIndex::Max) {
                linear.setup(R,minimum);
                for(auto& a:A)if(a.n>=minimum)a=linearWord(a);
                for(auto& b:B)if(b.n>=minimum){
                    int len=b.n;b=linearWord(b);reduced|=(b.n!=len);
                }
                return false;
            }
            for(auto& a:A) if(a.n>=minimum) a=shorten(a,R.data(),(int)R.size(),false);
            for(auto& b:B) if(b.n>=minimum){
                int len=b.n;b=shorten(b,R.data(),(int)R.size(),false);reduced|=(b.n!=len);
            }
        }
        return false;
    }
    void visit(const int32_t* e) {
        int u=e[0],v=e[1],p=e[2],q=e[3];
        if(!B[u].p) { std::swap(u,v); std::swap(p,q); }
        begin();
        if(q) push(-q);
        if(p) push(p);
        concat(B[u]);
        if(!B[v].p) B[v]=end();
        else {
            inverse(B[v]);
            if(top!=start) R.push_back(primitive(end()));
        }
    }
    // Each cycle starts and ends at column 0; all other synthetic columns
    // are private to that cycle. Equal images on different cycles are legal.
    std::vector<int> cycleEnds;
    bool repeatedColumns() const {
        int first=1;
        for(int last:cycleEnds) {
            for(int i=first;i<last;i++) {
                Word w=B[i];
                if(!w.n) return true; // equals the common base
                for(int j=first;j<i;j++)
                    if(B[j].n==w.n && !std::memcmp(B[j].p,w.p,w.n*sizeof(*w.p)))
                        return true;
            }
            first=last;
        }
        return false;
    }
public:
    // Each input word is a list of row labels p0,q0,... (length in
    // labels, not edges). Return 3 to request certificate() as in classify.
    int classifyBouquet(int n,const Word* words,int number,bool distinctColumns=true) {
        if(n<1 || n>MaxDimension || !words || number<1 || number>MaxDepth) return -1;
        int k=1,depth=0;
        for(int i=0;i<number;i++) {
            Word w=words[i];
            if(!w.p || w.n<2 || (w.n&1) || w.n/2>MaxDepth-depth) return -1;
            depth+=w.n/2;
            k+=w.n/2-1;
        }
        if(k>MaxDimension) return -1;
        try {
            rank=0; top=0;
            A.resize(n); B.resize(k); R.clear(); renumber.assign(n,1);
            cycleEnds.clear();
            A[0]=B[0]={arena.get(),0};
            for(int i=1;i<n;i++) A[i]=letter(i);
            int next=1;
            for(int i=0;i<number;i++) {
                Word w=words[i];
                int u=0;
                for(int j=0;j<w.n;j+=2) {
                    int p=w[j],q=w[j+1];
                    if((unsigned)p>=(unsigned)n || (unsigned)q>=(unsigned)n) return -1;
                    begin();
                    if(q) push(-q);
                    if(p) push(p);
                    concat(B[u]);
                    if(j+2<w.n) { u=next++; B[u]=end(); }
                    else if(top!=start) R.push_back(primitive(end()));
                }
                cycleEnds.push_back(next);
            }
            // In a presentation with two arbitrary generators, only the
            // original marks 1,x,y are distinct. Paths encoding relations
            // may visit a column any number of times, even on one path.
            if(!distinctColumns){ B.clear();return finish(n,n); }
            return finish<true>(n,n);
        } catch(const Overflow&) { return -1; }
        catch(const std::bad_alloc&) { return -1; }
    }
private:
    int run(int n,int k,const int32_t* edges,int depth,bool usePrefix=true) {
        top=0; rank=0; reduced=false;
        if(usePrefix && depth>n && depth<=PD+1 && n<=PN && k<=PK && replay(n,k,edges,depth-1))
            return finish(n,n);
        top=0;
        A.resize(n); B.assign(k,Word{}); R.clear(); renumber.assign(n+k,1);
        A[0]=B[0]={arena.get(),0};
        for(int i=1;i<n;i++) A[i]=letter(i);
        int next=n;
        pending.clear();
        for(int i=0;i<depth;i++) {
            auto e=edges+4*i;
            if((unsigned)e[0]>=(unsigned)k || (unsigned)e[1]>=(unsigned)k ||
               (unsigned)e[2]>=(unsigned)n || (unsigned)e[3]>=(unsigned)n) return -1;
            if(pending.empty() && (B[e[0]].p || B[e[1]].p)) visit(e);
            else pending.push_back(i);
        }
        while(!pending.empty()) {
            auto it=std::find_if(pending.begin(),pending.end(),[&](int i) {
                return B[edges[4*i]].p || B[edges[4*i+1]].p;
            });
            if(it==pending.end()) B[edges[4*pending.front()]]=letter(next++);
            else { visit(edges+4*(*it)); pending.erase(it); }
        }
        for(int i=1;i<k;i++) if(!B[i].p) B[i]=letter(next++);
        return finish(n,next);
    }
    template<bool Grouped=false>
    int finish(int n,int next,BasisMoves* moves=nullptr,int balance=0,bool inherited=false) {
        if(next==n && !R.empty()) if(int result=eliminate<Grouped>(nullptr,moves,balance,inherited)) return result;
        if(duplicates(A)||(Grouped?repeatedColumns():duplicates(B))) return 1;
        for(int i=1;i<next;i++) if(renumber[i]) renumber[i]=++rank;
        if(rank<2) return 2;
        if(R.empty()) return 0;
        if(rank!=next-1) for(auto& w:R) {
            begin();
            for(int x:w) {
                int id=renumber[std::abs(x)];
                if(!id) throw Overflow{};
                push(x<0?-id:id);
            }
            w=end();
        }
        return 3;
    }
public:
    // A snapshot is local to one DFS frame. It owns every pointer it
    // stores. Its alphabet generates the normalised row subgroup. In rank two
    // the two letters need not be literal original row coordinates.
    struct Basis {
        std::vector<int32_t> letters;
        std::vector<Word> words;
        int n=0,k=0,r=0;
        bool reduced=false;
        Basis()=default;
        Basis(const Basis&)=delete;
        Basis& operator=(const Basis&)=delete;
        Basis(Basis&&)=default;
        Basis& operator=(Basis&&)=default;
    };
    void saveBasis(Basis &b,bool extended=false) const {
        // An in-place refresh must not invalidate borrowed parent words.
        if(!b.letters.empty()&&!A.empty()&&A[0].p==b.letters.data()){
            Basis next;saveBasis(next,extended);b=std::move(next);return;
        }
        b.r=0;b.reduced=reduced;
        int len=0;
        for(auto w:A)len+=w.n;
        for(auto w:B)len+=w.n;
        for(auto w:R)len+=w.n;
        if(len>(extended?16384:1024) || A.size()+B.size()+R.size()>(extended?640u:128u))return;
        b.n=int(A.size());b.k=int(B.size());b.r=rank;
        b.letters.resize(len);
        b.words.resize(A.size()+B.size()+R.size());
        int32_t* ptr=b.letters.data();
        Word* to=b.words.data();
        auto store=[&](Word w,bool remap){
            *to++={ptr,w.n};
            if(remap)for(int x:w)*ptr++=x<0?-renumber[-x]:renumber[x];
            else {std::copy_n(w.p,w.n,ptr);ptr+=w.n;}
        };
        bool remap=rank+1!=b.n;
        for(auto w:A)store(w,remap);
        for(auto w:B)store(w,remap);
        // finish() has already densely numbered the relators.
        for(auto w:R)store(w,false);
    }
    // A hypothetical equation, using only marks which survive in every
    // realization of the dense parent. No product coordinates are assumed.
    static Word root(Word w){return primitive(w);}
    bool cachedShort(Word w,PrePair* pair){
        if(!pair||w.n>31||!w.n)return shortProof(w);
        return pair->word(w,[&]{return shortProof(w);});
    }
    int impose(const Basis &b,Word w,PrePair* pair=nullptr){
        try{
            if(!w.n||b.r<2||b.r>3)return -1;
            int n=b.r+1;
            top=0;reduced=false;
            if(n==3&&(w.n<=4||singleton(w)||cachedShort(w,pair)))return 2;
            A.resize(n);A[0]={arena.get(),0};B.clear();
            for(int i=1;i<n;i++)A[i]=letter(i);
            R.assign(b.words.begin()+b.n+b.k,b.words.end());
            R.push_back(w);
            rank=0;renumber.assign(n,1);
            return finish(n,n);
        }catch(const Overflow&){return -1;}
         catch(const std::bad_alloc&){return -1;}
    }
    // Only on connected parents. For a fresh column the equation gives
    // its word uniquely. For an existing column append one cyclic equation.
    // A short proof about this equation needs no other substitutions.
    int extend(const Basis &b,const int32_t* e,PrePair* pair=nullptr,
               BasisMoves* moves=nullptr,Collect* collect=nullptr) {
        try {
            const int n=b.n,k=b.k;
            // A disconnected component can contribute an extra letter.
            // extend() numbers a connected basis in 1..n-1 only.
            if(b.r>=n)return -1;
            const Word* a=b.words.data();
            const Word* c=a+n;
            const int i=e[0],j=e[1],p=e[2],q=e[3];
            if(!b.r||i>=k||j>k)return -1;
            top=0;reduced=b.reduced;
            begin();inverse(a[q]);concat(a[p]);concat(c[i]);
            if(j<k)inverse(c[j]);
            Word w=j==k?end():primitive(end());
            if(collect&&b.r>2&&w.n>1){
                for(auto it=c+k;it!=a+b.words.size();++it)if(collect->parse(*it)){
                    begin();
                    collect->normal(w,[&](int t){push(t);});
                    if(end().n!=w.n || std::memcmp(end().p,w.p,w.n*sizeof(int32_t))){
                        ++collect->changes;
                        w=j==k?end():primitive(end());
                    }
                    break;
                }
            }
            if(j==k){
                for(int l=0;l<k;l++)if(w.n==c[l].n &&
                        (!w.n||!std::memcmp(w.p,c[l].p,w.n*sizeof(*w.p))))return 1;
            }else if(w.n){
                if(w.n==1 || (w.n==2 && (w[0]<0)!=(w[1]<0)))return 1;
                if(b.r==2 && (w.n<=4||singleton(w)))return 2;
                if(pair&&b.r==2&&b.words.size()==size_t(n+k+1)){
                    int hit=pair->lookup(b.words.back(),w);
                    if(hit)return hit;
                }
                if(pair&&b.r==2&&pair->word(w,[&]{return shortProof(w);}))return 2;
            }
            A.assign(a,c);B.assign(c,c+k);
            R.assign(c+k,a+b.words.size());
            if(j==k||!w.n){
                if(j==k)B.push_back(w);
                rank=b.r;
                renumber.resize(n);
                for(int t=1;t<=b.r;t++)renumber[t]=t;
                return 0; // the parent has already passed
            }
            R.push_back(w);
            if(collect&&b.r>2&&b.letters.size()>1024){
                size_t len=0;
                for(auto v:R)len+=v.n;
                if(len>384){
                    ++collect->deferred;
                    rank=b.r;
                    renumber.resize(n);
                    for(int t=1;t<=b.r;t++)renumber[t]=t;
                    return 3;
                }
            }
            renumber.resize(n);
            for(int t=1;t<n;t++)renumber[t]=t<=b.r;
            rank=0;
            return finish(n,n,moves,collect&&b.r>2?collect->rows:0,!collect&&b.r>2);
        }catch(const Overflow&) {return -1;}
         catch(const std::bad_alloc&) {return -1;}
    }
    const Word* rows() const { return A.data(); }
    const Word* columns() const { return B.data(); }
    int rank=0;
    bool reduced=false;
    std::vector<Word> R;
    int trial(int n,int k,const int32_t* edges,int depth,int budget=65536){
        struct Guard {int &cap; ~Guard(){cap=limit;}} guard{capacity};
        if(n>PN||k>PK||budget<65536)capacity=std::min(budget,limit);
        return classify(n,k,edges,depth);
    }
    // Disconnected subgraphs and arbitrary column numbering are legal.
    // Force a rebuild independent of all previous traversal state.
    int pattern(int n,int k,const int32_t* edges,int depth){
        if(n<2||k<2||n>36||k>36||depth<2||depth>18)return -1;
        try { return run(n,k,edges,depth,false); }
        catch(const Overflow&){return -1;}
    }
    int classify(int n,int active,const int32_t* edges,int depth) {
        if(n<1 || n>MaxDimension || active<1 || active>MaxDimension ||
           depth<0 || depth>MaxDepth || (depth && !edges)) return -1;
        try { return run(n,active,edges,depth); }
        catch(const Overflow&) { return -1; }
        catch(const std::bad_alloc&) { return -1; }
    }
private:
    // On a single primitive cyclic word, the Nielsen move
    // a -> ab, -a -> -b -a changes length by
    // count(±a) - 2 * (#a,-b + #b,-a), including the wraparound.
    // These are the only cancellations. A strict decrease is enough:
    // we need just one proof, not a simultaneous normal form.
    static bool simple(Word w){
        if(w.n<=4)return true;
        // A conjugate taking y to a nonzero power of y, or the reverse.
        for(int k=0;k<w.n;k++){
            const int x=w[k],y=w[k+1==w.n?0:k+1];
            if(std::abs(x)==std::abs(y))continue;
            auto at=[&](int i){return w[k+i<w.n?k+i:k+i-w.n];};
            int i=2;
            while(i<w.n&&at(i)==y)++i;
            if(i+1>=w.n||at(i)!=-x||(i!=2&&i+2!=w.n))continue;
            ++i;
            while(i<w.n&&std::abs(at(i))==std::abs(y))++i;
            if(i==w.n)return true;
        }
        return false;
    }
    bool shortProof(Word w) {
        for(int depth=0;depth<=8;depth++){
            if(w.n<=4)return true;
            // Each pair contributes exactly once, including the wrap.
            // Values ±1, ±2 give 16 distinct slots in [-12,12]+12.
            int hist[25]={},ones=0,prev=w[w.n-1];
            for(int x:w){
                ++hist[12+5*prev+x];
                ones+=std::abs(x)==1;
                prev=x;
            }
            const int counts[2]={ones,w.n-ones};
            if(counts[0]<=1||counts[1]<=1)return true;
            // simple() needs exactly x and -x outside the two y-runs.
            if((counts[0]==2||counts[1]==2)&&simple(w))return true;
            if(depth==8)return false;
            int win=0,a=0,b=0;
            for(int u:{1,2})for(int sign:{1,-1}){
                const int v=sign*(3-u);
                const int cross=hist[12+5*u-v]+hist[12+5*v-u];
                const int gain=2*cross-counts[u-1];
                if(gain>win){win=gain;a=u;b=v;}
            }
            if(!win)return false;
            begin();
            for(int x:w){
                if(x==-a)push(-b);
                push(x);
                if(x==a)push(b);
            }
            w=primitive(end());
            if(!w.n)return false;
        }
        return false;
    }
public:
    bool localSolvable(PrePair* pair=nullptr) {
        int saved=top;
        bool ok=false;
        try{
            for(auto w:R)if(w.n<=128&&cachedShort(w,pair)){ok=true;break;}
        }catch(const Overflow&){}
        top=saved;
        return ok;
    }
private:
    // At rank two a single Tietze elimination leaves at most one
    // generator. All remaining nonempty primitive powers then eliminate
    // it too, so this candidate always beats every rank-two score.
    using Presentation=std::vector<Word>;
    bool simplify(Presentation& P) {
        filter.base={};index.base={};
        Misses misses(P.size());
        for(int rounds=0;rounds<32;rounds++) {
            bool changed=false;
            for(int i=0;i<(int)P.size();i++) for(int j=0;j<(int)P.size();j++) {
                Word a=P[i],b=P[j];
                if(i==j || a.n>b.n || misses.known(i,j)) continue;
                misses.remember(i,j);
                if(indexed(a)){
                    int d,h,pos;
                    if(!index.match<true>(a,b,d,h,pos))continue;
                    Word w=reduceAt(a,b,d,h,pos,true);
                    misses.replace(j,!w.n);
                    if(w.n)P[j]=w;
                    else P.erase(P.begin()+j);
                    changed=true;
                    goto nextRound;
                }
                if(!filter.possible(a,b)) continue;
                for(int d:{1,-1}) for(int k=d==1?0:a.n-1;k>=0 && k<a.n;k+=d)
                    for(int l=0;l<b.n;l++) {
                        if(d*a[k]!=b[l]) continue;
                        int h=k,p=l,m=1;
                        for(;m<a.n;m++) {
                            h=step(h,d,a.n); p=step(p,1,b.n);
                            if(d*a[h]!=b[p]) break;
                        }
                        if(m*2<=a.n) continue;
                        begin(); h=k;
                        for(int t=m;t<a.n;t++) {
                            h=step(h,-d,a.n);
                            push(-d*a[h]);
                        }
                        for(int t=l+m;t<l+b.n;t++) push(b[t<b.n?t:t-b.n]);
                        Word w=primitive(end());
                        misses.replace(j,!w.n);
                        if(w.n) P[j]=w;
                        else P.erase(P.begin()+j);
                        changed=true;
                        goto nextRound;
                    }
            }
        nextRound:
            if(!changed) break;
        }
        for(Word w:P) {
            int ones=0;
            for(int x:w) ones+=std::abs(x)==1;
            if(ones==1 || w.n-ones==1) return true;
        }
        return false;
    }
    static bool kind(const Presentation& P) {
        for(Word w:P) {
            if(w.n<=4) return true;
            for(int k=0;k<w.n;k++) {
                auto a=[&](int i) { return w[k+i<w.n?k+i:k+i-w.n]; };
                if(std::abs(a(0))==std::abs(a(1))) continue;
                int i=2;
                while(i<w.n && a(i)==a(1)) ++i;
                if(i+1>=w.n || a(i)!=-a(0) || std::min(i-1,w.n-i-1)!=1) continue;
                ++i;
                while(i<w.n && std::abs(a(i))==std::abs(a(1))) ++i;
                if(i==w.n) return true;
            }
        }
        return false;
    }
    Presentation cur,best,candidate,rels;
    bool improve() {
        cur.clear();
        for(Word w:R) cur.push_back(primitive(w));
        if(simplify(cur)) return true;
        auto score=[](const Presentation& P) {
            int total=0;
            for(Word w:P) total+=w.n;
            return total;
        };
        for(int depth=0;depth<8;depth++) {
            int current=score(cur),low=current;
            for(int a:{1,2}) for(int sign:{1,-1}) {
                int b=(3-a)*sign;
                candidate.clear();
                for(Word w:cur) {
                    begin();
                    for(int x:w) {
                        if(x==-a) push(-b);
                        push(x);
                        if(x==a) push(b);
                    }
                    Word u=primitive(end());
                    if(u.n) candidate.push_back(u);
                }
                if(simplify(candidate)) return true;
                int val=score(candidate);
                if(val<low) { low=val; best.swap(candidate); }
            }
            if(low==current) break;
            cur.swap(best);
        }
        return kind(cur);
    }

    // Unsigned arithmetic implements the JS 32-bit modular potentials.
    using U=uint32_t;
    static constexpr int cap=96;
    static constexpr U hi=0xffff0000u,lo=65535;
    std::array<U,cap+1> F;
    struct Merge { U u,v,d; };
    std::vector<Merge> queue;
    std::vector<U> table;
    int width=0,names=0;
    int unit() {
        F[++names]=0;
        std::fill_n(table.data()+names*width,width,0u);
        return names;
    }
    void put(int a,int s,int b,U d) {
        table[a*width+s]=d|b;
        table[b*width+(s^1)]=(-d)|a;
    }
    U find(U i) const {
        while(U p=F[i&lo]) i=(i&hi)+p;
        return i;
    }
    bool unite(U x,U y,U d) {
        queue.clear();
        queue.push_back({x,y,d});
        while(!queue.empty()) {
            Merge m=queue.back(); queue.pop_back();
            U u=find(m.u), v=find(m.v), e=m.d+(v&hi)-(u&hi);
            int a=u&lo,b=v&lo;
            if(a==b) { if(e) return true; continue; }
            if(a<b) { std::swap(a,b); e=-e; }
            F[a]=b|e;
            for(int j=a*width,i=b*width,stop=j+width;j<stop;j++,i++) {
                U w=table[j];
                if(!w) continue;
                U z=table[i];
                if(!z) table[i]=w-e;
                else queue.push_back({w,z,e});
            }
        }
        return false;
    }
    int scan(int v,Word w,bool full) {
        U x=v,y=v,j;
        int l=0,h=w.n;
        while(l<h && (j=table[(x&lo)*width+w[l]])) { ++l; x=find((x&hi)+j); }
        while(l<h && (j=table[(y&lo)*width+(w[h-1]^1)])) { --h; y=find((y&hi)+j); }
        U d=(y&hi)-(x&hi);
        x&=lo; y&=lo;
        if(full) {
            if(names+h-l-1>cap) return -1;
            while(l+1<h) {
                int s=w[l++],r=unit();
                put(x,s,r,0);
                if(x==y && s==(w[h-1]^1)) { --h; y=r; }
                x=r;
            }
        }
        if(l==h) return x==y ? d!=0 : unite(x,y,d);
        if(l+1==h) put(x,w[l],y,d);
        return 0;
    }
    bool prove(int base) {
        names=0; unit();
        put(1,base,1,1u<<16);
        int i=1,nr=(int)rels.size();
        auto skip=[&](int z,Word w) {
            return !table[z+w[0]] && !table[z+(w[w.n-1]^1)] && w.n!=1;
        };
        for(;i<=names;i++) {
            if(F[i]) continue;
            int z=i*width,done=0;
            for(int pass=0;pass<(nr<=30?2:1);pass++) for(int r=0;r<nr && !F[i];r++) {
                Word w=rels[r];
                if(nr<=30) {
                    if(!pass && skip(z,w)) continue;
                    if(pass && (done>>r&1)) continue;
                    done|=1<<r;
                }
                int v=scan(i,w,true);
                if(v>0) return true;
                if(v<0) goto partial;
            }
            if(F[i]) continue;
            int count=0;
            for(int j=z;j<z+width;j++) count+=!table[j];
            if(names+count>cap) break;
            for(int j=0;j<width;j++) if(!table[z+j]) put(i,j,unit(),0);
        }
    partial:
        for(int j=i;j<=names;j++) for(Word w:rels) {
            if(F[j]) break;
            if(!skip(j*width,w) && scan(j,w,false)>0) return true;
        }
        for(int j=1;j<=names;j++) if(!F[j])
            for(int t=j*width;t<(j+1)*width;t++) if(!table[t]) return false;
        return true;
    }
    // Exponent sums give the universal rational abelian quotient.
    // If its dimension is >=2 no cyclic subgroup has finite index.
    // A coordinate can vanish identically only when a reduced row is
    // supported at that coordinate alone. Overflow risk => run all tests.
    template<int Width, class Mask=uint64_t> Mask possibleMarkers() const {
        constexpr Mask all=~Mask(0);
        if(rank<3 || rank>Width || R.empty() || R.size()>8) return all;
        int64_t rows[8][Width]{};
        int nr=0;
        for(auto w:R) {
            for(int x:w) rows[nr][std::abs(x)-1]+=x>0?1:-1;
            ++nr;
        }
        auto supports=[&](int i) {
            Mask s=0;
            for(int j=0;j<rank;j++)if(rows[i][j])s|=Mask(1)<<j;
            return s && !(s&(s-1))?s:Mask(0);
        };
        if(nr==1)return supports(0);
        int height=0;
        for(int j=0;j<rank && height<nr;j++) {
            int k=height;
            while(k<nr&&!rows[k][j])++k;
            if(k==nr)continue;
            if(height>=rank-2)return all;
            if(k!=height)std::swap(rows[k],rows[height]);
            const int64_t p=rows[height][j];
            for(int i=0;i<nr;i++) if(i!=height && rows[i][j]) {
                const int64_t v=rows[i][j];
                for(int c=0;c<rank;c++){
                    int64_t x=rows[i][c]*p-rows[height][c]*v;
                    if(x>1000000000 || x< -1000000000)return all;
                    rows[i][c]=x;
                }
            }
            ++height;
        }
        Mask result=0;
        for(int i=0;i<height;i++)result|=supports(i);
        return result;
    }
    int check(bool tablesFirst,TailCosets* deeper,int capacity,bool rotate,bool enriched) {
        if(rank<2 || rank>MaxDimension*2 || R.empty()) return -1;
        if(!tablesFirst&&rank==2 && improve()) return 2;
        if(deeper&&tablesFirst&&rank==2&&R.size()>=2&&R.size()<=8&&
           std::all_of(R.begin(),R.end(),[](Word w){return w.n>=2&&w.n<=64;})){
            // Only the internal two-generator certificate has the
            // noncyclicity hypothesis for both transformed markers.
            if(enriched ? deeper->solve<true,true,true>(R.data(),int(R.size()),capacity,true)
                        : deeper->run(R,capacity,rotate))return 4;
            return improve()?2:0;
        }
        const uint64_t markers=tablesFirst&&rank>16?possibleMarkers<64>():possibleMarkers<16>();
        if(!markers)return 0;
        width=2*rank;
        table.resize((cap+1)*width);
        rels.clear();
        for(Word w:R) {
            if(w.n>limit-top) throw Overflow{};
            int at=top;
            for(int x:w) arena[top++]=2*(std::abs(x)-1)+(x<0);
            rels.push_back({arena.get()+at,w.n});
        }
        // Stable ordering without temporary heap storage for small inputs.
        auto less=[](Word a,Word b){ return a.n<b.n; };
        if(rels.size()>32) std::stable_sort(rels.begin(),rels.end(),less);
        else for(int i=1;i<(int)rels.size();i++) {
            Word w=rels[i]; int j=i;
            while(j && less(w,rels[j-1])) { rels[j]=rels[j-1]; --j; }
            rels[j]=w;
        }
        for(int j=0;j<rank;j++) if((rank>64 || (markers>>j&1)) && prove(2*j)) return 4;
        if(tablesFirst&&rank==2&&improve())return 2;
        return 0;
    }
public:
    // For oversized inner presentations, avoid a sweep over all
    // generators if the rational quotient rules out every marker.
    bool noWideMarker()const{
#if defined(__SIZEOF_INT128__)
        return rank>64&&rank<=128&&R.size()<=8&&!possibleMarkers<128,__uint128_t>();
#else
        return false;
#endif
    }
    // Only call after a successful classify() == 3. R points into arena.
    int certificate(bool tablesFirst=false,TailCosets* deeper=nullptr,int rows=0,bool rotate=false,bool enriched=false) {
        int saved=top,result=-1;
        try { result=check(tablesFirst,deeper,rows,rotate,enriched); }
        catch(const Overflow&) {}
        catch(const std::bad_alloc&) {}
        top=saved;
        return result;
    }
    // Packed [rank, count, length, ...letters, length, ...letters, ...].
    // Copy inputs so subsequent calls never depend on JS buffer lifetime.
    int certificate(const int32_t* p,size_t size) {
        if(size<2 || p[0]<2 || p[0]>MaxDimension*2 || p[1]<1 || p[1]>MaxDepth) return -1;
        rank=p[0]; int count=p[1];
        top=0; R.clear();
        size_t i=2;
        try {
            for(int j=0;j<count;j++) {
                if(i>=size) return -1;
                int n=p[i++];
                if(n<1 || n>limit-top || size-i<(size_t)n) return -1;
                for(int t=0;t<n;t++) {
                    int x=p[i+t];
                    if(!x || x < -rank || x > rank || x==-int64_t(p[i+(t+1==n?0:t+1)])) return -1;
                    arena[top+t]=x;
                }
                R.push_back({arena.get()+top,n});
                i+=n; top+=n;
            }
            return certificate();
        } catch(const std::bad_alloc&) { return -1; }
    }
};
} // namespace kap
