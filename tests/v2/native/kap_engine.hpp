#pragma once
#include <algorithm>
#include <array>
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
    int top=0, start=0;
    std::vector<Word> A,B;
    std::vector<int> count,renumber,pending;
    static constexpr int MaxDimension=4096;
    static constexpr int MaxDepth=65536;

    void begin() { start=top; }
    void push(int x) {
        if(top>start && arena[top-1]==-x) { --top; return; }
        if(top==limit) throw Overflow{};
        arena[top++]=x;
    }
    void concat(Word w) { for(int x:w) push(x); }
    void inverse(Word w) { for(int i=w.n;i;) push(-w[--i]); }
    Word end() const { return {arena.get()+start,top-start}; }
    Word letter(int i) { begin(); push(i); return end(); }
    static Word primitive(Word w) {
        while(w.n>=2 && w[0]==-w[w.n-1]) { ++w.p; w.n-=2; }
        for(int p=1;p*2<=w.n;p++) {
            if(w[p]!=w[0] || w.n%p) continue;
            int i=p+1;
            while(i<w.n && w[i]==w[i-p]) ++i;
            if(i==w.n) { w.n=p; break; }
        }
        return w;
    }
    static bool duplicates(const std::vector<Word>& words) {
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
    bool eliminate() {
        filter.base={};
        Misses misses(R.size());
        count.resize(A.size());
        for(;;) {
            int best=limit+1,id=0,at=-1;
            for(int j=0;j<(int)R.size();j++) {
                Word w=R[j];
                if(w.n>=best) continue;
                std::fill(count.begin(),count.end(),0);
                for(int x:w) ++count[std::abs(x)];
                for(int a=1;a<(int)A.size();a++) if(count[a]==1) {
                    best=w.n; id=a; at=j; break;
                }
            }
            if(at>=0) {
                Word w=R[at];
                // A surviving generator still appears as a singleton row.
                // Equating it to 1 or to another positive survivor creates
                // duplicate A rows. All later rewrites preserve equality.
                if(w.n==1 || (w.n==2 && (w[0]<0)!=(w[1]<0))) return true;
                renumber[id]=0;
                int h=0;
                while(std::abs(w[h])!=id) ++h;
                int g=w[h];
                begin();
                for(int i=h+1;i<w.n;i++) push(w[i]);
                for(int i=0;i<h;i++) push(w[i]);
                Word v=end();
                begin(); inverse(v);
                Word z=end();
                for(auto& a:A) a=substitute(a,g,z,v);
                for(auto& b:B) b=substitute(b,g,z,v);
                int n=0;
                for(int j=0;j<(int)R.size();j++) if(j!=at) {
                    Word u=substitute(R[j],g,z,v,true);
                    if(u.n) R[n++]=u;
                }
                R.resize(n);
                misses.reset(R.size());
                if(R.empty()) break;
                continue;
            }
            bool changed=false;
            for(int i=0;i<(int)R.size() && !changed;i++)
                for(int j=0;j<(int)R.size();j++) if(i!=j && R[i].n<=R[j].n) {
                    if(misses.known(i,j)) continue;
                    if(!filter.possible(R[i],R[j])) {
                        misses.remember(i,j);
                        continue;
                    }
                    Word w=shorten(R[j],&R[i],1,true);
                    if(w.n<R[j].n) {
                        misses.replace(j,!w.n);
                        if(w.n) R[j]=w;
                        else R.erase(R.begin()+j);
                        changed=true;
                        break;
                    }
                    misses.remember(i,j);
                }
            if(!changed) break;
        }
        if(!R.empty()) {
            if(duplicates(A)||duplicates(B)) return true;
            for(auto& a:A) a=shorten(a,R.data(),(int)R.size(),false);
            for(auto& b:B) b=shorten(b,R.data(),(int)R.size(),false);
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
    int run(int n,int k,const int32_t* edges,int depth) {
        top=0; rank=0;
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
        if(next==n && !R.empty() && eliminate()) return 1;
        if(duplicates(A)||duplicates(B)) return 1;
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
    int rank=0;
    std::vector<Word> R;
    int classify(int n,int active,const int32_t* edges,int depth) {
        if(n<1 || n>MaxDimension || active<1 || active>MaxDimension ||
           depth<0 || depth>MaxDepth || (depth && !edges)) return -1;
        try { return run(n,active,edges,depth); }
        catch(const Overflow&) { return -1; }
        catch(const std::bad_alloc&) { return -1; }
    }
private:
    // At rank two a single Tietze elimination leaves at most one
    // generator. All remaining nonempty primitive powers then eliminate
    // it too, so this candidate always beats every rank-two score.
    using Presentation=std::vector<Word>;
    bool simplify(Presentation& P) {
        filter.base={};
        Misses misses(P.size());
        for(int rounds=0;rounds<32;rounds++) {
            bool changed=false;
            for(int i=0;i<(int)P.size();i++) for(int j=0;j<(int)P.size();j++) {
                Word a=P[i],b=P[j];
                if(i==j || a.n>b.n || misses.known(i,j)) continue;
                misses.remember(i,j);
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
    int check() {
        if(rank<2 || rank>MaxDimension*2 || R.empty()) return -1;
        if(rank==2 && improve()) return 2;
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
        for(int j=0;j<rank;j++) if(prove(2*j)) return 4;
        return 0;
    }
public:
    // Only call after a successful classify() == 3. R points into arena.
    int certificate() {
        int saved=top,result=-1;
        try { result=check(); }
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
