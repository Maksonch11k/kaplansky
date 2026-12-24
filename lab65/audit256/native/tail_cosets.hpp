#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <type_traits>
#include <vector>
#if defined(__SSE2__)
#include <emmintrin.h>
#endif

namespace kap {
// A period giving a proper power divides the length. Visit the same
// candidate periods in ascending order, without integer division.
struct Periods64 {
    uint32_t bits[65]{};
    constexpr Periods64(){
        for(int p=1;p<=32;++p)
            for(int n=p+p;n<=64;n+=p)bits[n]|=uint32_t(1)<<(p-1);
    }
};
inline constexpr Periods64 periods64{};
// Low-rank HLT. Entries are a coset number in the low bits and a
// modular power of the chosen generator in the high bits.
template<int Rank,int Capacity>
struct TrialTable {
    static_assert(Rank==2||Rank==3);
    static_assert(Capacity>0&&Capacity<65536);
    static constexpr int Max=Capacity, Degree=2*Rank;
    static constexpr int Rotations=Rank==2?4:5, Prefix=Rank==2?16:5;
    using V=uint32_t;
    static constexpr V mask=65535u,upper=~mask;
    int n,limit;
    alignas(64) V F[Max+1];alignas(64) V T[Max+1][Degree];
    struct Join{V x,y;};
    Join stack[Degree*Max+1];
    struct Spelling {int size;uint8_t w[64];} rel[8*Rotations+9];
    int added=0;
    V find(V i){
        while(V v=F[i&mask])i=(i&upper)+v;
        return i;
    }
    int unit(){
        int i=++n; F[i]=0;for(auto &slot:T[i])slot=0;return i;
    }
    void put(int a,int s,int b,V d){
        T[a][s]=d|b; T[b][s^1]=(-d)|a;
    }
    bool join(V x,V y,V d){
        // Each union permanently removes a representative and adds
        // at most Degree pending joins. This bounds the entire stack.
        // d occupies high bits only, so find(x-d) == find(x)-d.
        // Store the shifted left endpoint directly in each pending pair.
        int count=1;stack[0]={x-d,y};
        do{
            auto z=stack[--count];
            V u=find(z.x),v=find(z.y),e=(v&upper)-(u&upper);
            V a=u&mask,b=v&mask;
            if(a==b){if(e)return true;continue;}
            e=a<b?-e:e;
            V c=std::min(a,b);
            a=std::max(a,b);b=c;
            F[a]=b|e;
            // Merge four transitions in parallel. The lower row keeps
            // every occupied slot. A conflict is queued only if both
            // slots are defined, in exactly the original order.
#if defined(__SSE2__)
            const auto left=_mm_loadu_si128((const __m128i*)T[a]);
            const auto right=_mm_loadu_si128((const __m128i*)T[b]);
            const auto nol=_mm_cmpeq_epi32(left,_mm_setzero_si128());
            const auto nor=_mm_cmpeq_epi32(right,_mm_setzero_si128());
            const auto adjusted=_mm_sub_epi32(left,_mm_set1_epi32(e));
            const auto take=_mm_andnot_si128(nol,nor);
            const auto filled=_mm_or_si128(right,_mm_and_si128(take,adjusted));
            _mm_storeu_si128((__m128i*)T[b],filled);
            const auto lo=_mm_unpacklo_epi32(adjusted,right);
            const auto hi=_mm_unpackhi_epi32(adjusted,right);
            unsigned bits=15^_mm_movemask_ps(_mm_castsi128_ps(_mm_or_si128(nol,nor)));
            _mm_storel_epi64((__m128i*)&stack[count],lo);count+=bits&1;
            _mm_storel_epi64((__m128i*)&stack[count],_mm_srli_si128(lo,8));count+=(bits>>1)&1;
            _mm_storel_epi64((__m128i*)&stack[count],hi);count+=(bits>>2)&1;
            _mm_storel_epi64((__m128i*)&stack[count],_mm_srli_si128(hi,8));count+=bits>>3;
            constexpr int first=4;
#else
            constexpr int first=0;
#endif
            for(int s=first;s<Degree;s++){
                V w=T[a][s];
                V h=T[b][s];
                T[b][s]=h|((w-e)&-V((w!=0)&(h==0)));
                stack[count]={w-e,h};
                count+=int(w!=0)&int(h!=0);
            }
        }while(count);
        return false;
    }
    template<bool Full>
    int scan(int i,const Spelling& r){
        const auto* lo=r.w;const auto* hi=lo+r.size;
        V x=i,y=i,w;
        // A defined transition of a merged row still denotes the same
        // equality modulo the joins. Follow it directly. Resolve an empty
        // slot through F before any insertion. At a complete scan join()
        // resolves both endpoints, and equal row numbers cancel exactly.
        for(;;){
            while(lo<hi&&(w=T[x&mask][*lo])){x=(x&upper)+w;++lo;}
            if(lo==hi||!F[x&mask])break;
            x=(x&upper)+F[x&mask];
        }
        for(;;){
            while(hi>lo&&(w=T[y&mask][hi[-1]^1])){y=(y&upper)+w;--hi;}
            if(lo==hi||!F[y&mask])break;
            y=(y&upper)+F[y&mask];
        }
        V d=(y&upper)-(x&upper);
        x&=mask;y&=mask;
        if(Full){
            if(n+(hi-lo)-1>limit)return -1;
            while(hi-lo>=2&&x==y){
                int s=*lo++,t=unit();
                put(x,s,t,0);if(s==(hi[-1]^1)){--hi;y=t;}x=t;
            }
            // Once the ends differ, every new row is above y.
            while(hi-lo>=2){
                int s=*lo++,t=unit();put(x,s,t,0);x=t;
            }
        }
        if(hi==lo)return x==y?d!=0:join(x,y,d);
        if(hi-lo==1)put(x,*lo,y,d);
        return 0;
    }
    template<bool Short,bool Enriched=false>
    bool prove(int base,int nr,int total){
        n=0;
        unit();put(1,base,1,1u<<16);
        int i=1;
        for(;i<=n;i++)if(!F[i]){
            const int count=i<=(Enriched?60:Prefix)?total:nr;
            for(int r=0;r<count&&!F[i];++r){
                int v=scan<true>(i,rel[r]);if(v>0)return true;if(v<0)goto partial;
            }
            if(F[i])continue;
            for(int j=0;j<Degree;j++)if(!T[i][j]){
                if(n>=limit)goto partial;
                put(i,j,unit(),0);
            }
        }
        return true;
    partial:
        // An optional trial never turns budget exhaustion into a proof.
        if constexpr(Short)return false;
        // Preserve the full order, including all partial deductions.
        // scan() may merge the row or fill a slot used by the second
        // relation. Re-read its transitions after the first scan.
        if(nr==2){
            auto& a=rel[0];auto& b=rel[1];
            int a1=a.w[0],a2=a.w[a.size-1]^1,b1=b.w[0],b2=b.w[b.size-1]^1;
            for(int j=i;j<=n;++j)if(!F[j]){
                auto row=T[j];
                if(row[a1]|row[a2]){
                    if(scan<false>(j,a))return true;
                    if(F[j])continue;
                }
                if((row[b1]|row[b2])&&scan<false>(j,b))return true;
            }
        }else
        for(int j=i;j<=n;j++)if(!F[j]){
            for(int t=0;t<nr&&!F[j];++t){
                auto &s=rel[t];
                if(!T[j][s.w[0]]&&!T[j][s.w[s.size-1]^1])continue;
                if(scan<false>(j,s))return true;
            }
        }
        for(int j=1;j<=n;j++)if(!F[j])
            for(auto v:T[j])if(!v)return false;
        return true;
    }
    // A common prefix P of cyclic conjugates PU, PV gives U^-1 V = 1.
    // The originals stay in the table. These extra words are used only
    // on the first rows. See proofs/OVERLAP_RU.md.
    static int primitive(uint8_t*& x,int n){
        int l=0,r=0;
        for(int i=0;i<n;++i){
            if(r&&x[r-1]==(x[i]^1))--r;
            else x[r++]=x[i];
        }
        while(r>l+1&&x[l]==(x[r-1]^1)){++l;--r;}
        x+=l;r-=l;
#if defined(__GNUC__) || defined(__clang__)
        if(r<=64){
            for(uint32_t bits=periods64.bits[r];bits;bits&=bits-1){
                int p=1+__builtin_ctz(bits);
                if(x[p]==x[0]&&!std::memcmp(x+p,x,r-p))return p;
            }
            return r;
        }
#endif
        for(int p=1;p*2<=r;p++)
            if(r%p==0&&!std::memcmp(x+p,x,r-p))return p;
        return r;
    }
    static int triple(const uint8_t* w){
        return w[0]*16+w[1]*4+w[2];
    }
    static void turn(Spelling& to,const Spelling& from,int offset){
        to.size=from.size;
        std::rotate_copy(from.w,from.w+offset,from.w+from.size,to.w);
    }
    static void copy(Spelling& to,const Spelling& from){
        to.size=from.size;
        std::memcpy(to.w,from.w,from.size);
    }
    // A move sends a signed letter a to a b. Each a (-b) or
    // b (-a) removes two letters from the expanded cyclic word.
    // In rank three preserve an original marker. In rank two the
    // resulting pair must still generate a noncyclic subgroup.
    template<class Trace=std::nullptr_t>
    unsigned nielsen(int nr,Trace record=nullptr){
        unsigned changed=0;
        for(int turn=0;turn<4;turn++){
            int hist[Degree][Degree]{},cnt[Rank]{};
            for(int i=0;i<nr;i++){
                int y=rel[i].w[rel[i].size-1];
                for(int j=0;j<rel[i].size;j++){
                    int x=rel[i].w[j];
                    ++hist[y][x^1];++hist[x^1][y];++cnt[x/2];y=x;
                }
            }
            int best=0,a=-1,b=-1;
            for(int i=0;i<Degree;i++)for(int j=0;j<Degree;j++)if(i/2!=j/2){
               if constexpr(Rank==3)if((changed|(1u<<(i/2)))==7u)continue;
               int diff=2*hist[i][j]-cnt[i/2];
               if(diff>best){a=i;b=j;best=diff;}
            }
            if(a<0)break;
            Spelling more[8];
            for(int i=0;i<nr;i++){
                uint8_t tmp[128];int n=0;
                for(int j=0;j<rel[i].size;j++){
                   int x=rel[i].w[j];
                   if(x==(a^1))tmp[n++]=b^1;
                   tmp[n++]=x;
                   if(x==a)tmp[n++]=b;
                }
                auto q=tmp;n=primitive(q,n);
                if(n<2||n>64)return changed;
                more[i].size=n;
                std::memcpy(more[i].w,q,n);
            }
            for(int i=0;i<nr;i++)copy(rel[i],more[i]);
            changed|=1u<<(a/2);
            if constexpr(!std::is_same_v<Trace,std::nullptr_t>)record(a,b);
        }
        return changed;
    }
    template<class Hint>
    int overlaps(int nr,int total,Hint hint){
        if constexpr(Rank!=2)return total;
        // Eight originals give at most 28 pairs. Retain the three shortest
        // new consequences, breaking ties in input order.
        Spelling more[3];int count=0;
        for(int i=0;i<nr-1;++i){
            const auto& a=rel[i];const int n=a.size;
            if(n<3||n>32)continue;
            uint8_t u[128],v[64],x[64];
            for(int l=0;l<n;l++){
                u[l+n]=u[l]=a.w[l];
                u[3*n+l]=u[2*n+l]=a.w[n-l-1]^1;
            }
            int16_t prev[128],head[64];
            std::fill_n(head,64,int16_t(-1));
            for(int side:{0,2*n})for(int l=side;l<side+n;l++){
                int t=triple(u+l);
                prev[l]=head[t];head[t]=int16_t(l);
            }
            for(int j=i+1;j<nr;j++){
                const int m=rel[j].size;
                if(m<3||m>32)continue;
                std::memcpy(v,rel[j].w,m);std::memcpy(v+m,v,m);
                int best=std::max(2,n/3-1),r=-1,p=-1;
                for(int t=0;t<m;t++)for(int d=head[triple(v+t)];d>=0;d=prev[d]){
                    int k=3;while(k<n&&k<m&&u[d+k]==v[t+k])++k;
                    if(k>best){best=k;p=d;r=t;}
                }
                if(p<0)continue;
                int len=0;
                for(int l=n;l>best;--l)x[len++]=u[p+l-1]^1;
                for(int l=best;l<m;l++)x[len++]=v[r+l];
                auto z=x;len=primitive(z,len);
                if(!len||len>m+4)continue;
                if constexpr(!std::is_same_v<Hint,std::nullptr_t>)
                    if(hint(i,j,z,len))return -1;
                int pos=count;
                while(pos&&more[pos-1].size>len)--pos;
                if(pos>=3)continue;
                if(count<3)++count;
                for(int k=count-1;k>pos;--k)copy(more[k],more[k-1]);
                more[pos].size=len;
                std::memcpy(more[pos].w,z,len);
            }
        }
        for(int j=0;j<count;++j){
            // Preserve all old rotations. Put the new equation immediately
            // after the originals, before the longer rotation list.
            if(nr+j<total)copy(rel[total++],rel[nr+j]);
            else ++total;
            copy(rel[nr+j],more[j]);
            for(int t=1;t<3;++t)if(more[j].size*t/3)
                turn(rel[total++],more[j],more[j].size*t/3);
        }
        return total;
    }
    template<bool Short,bool Enriched=false,bool Nielsen=false,class Word,class Learn=std::nullptr_t>
    bool solve(const Word* R,int nr,int cap,bool rotate,Learn learn=nullptr){

        if(!nr||nr>8||cap>Max||cap<1)return false;
        Word order[8];
        for(int i=0;i<nr;i++){
            Word w=R[i];if(w.n>64||w.n<2)return false;
            int j=i;while(j&&order[j-1].n>w.n){order[j]=order[j-1];--j;}order[j]=w;
        }
        limit=cap;
        for(int i=0;i<nr;i++){
            Word w=order[i];auto& r=rel[i];r.size=w.n;
            for(int j=0;j<w.n;j++){
                int x=w[j];if(!x||x< -Rank||x>Rank)return false;
                r.w[j]=2*(std::abs(x)-1)+(x<0);
            }
        }
        // Each cyclic shift is a conjugate. On the first few rows it
        // exposes joins before long stretches of empty transitions form.
        // Partial scans at the allocation limit use the originals only.
        unsigned changed=0;
        if constexpr(Nielsen){
            static_assert(Short&&std::is_same_v<Learn,std::nullptr_t>);
            changed=nielsen(nr);
            // overlaps() compares the shorter cyclic word against
            // each rotation of the longer. Restore that order after
            // substitution, without reading unused Spelling bytes.
            if constexpr(Rank==2)if(changed)for(int i=1;i<nr;++i){
                Spelling word;copy(word,rel[i]);
                int j=i;
                while(j&&rel[j-1].size>word.size){copy(rel[j],rel[j-1]);--j;}
                copy(rel[j],word);
            }
        }
        int total=nr;
        if(rotate)for(int j=0;j<nr;++j){
            int last=0;
            for(int k=1;k<Rotations;++k){
                int offset=k*rel[j].size/Rotations;
                if(offset==last)continue;
                last=offset;
                auto& r=rel[total++];
                r.size=rel[j].size;
                const auto* w=rel[j].w;
                std::rotate_copy(w,w+offset,w+r.size,r.w);
            }
        }
        if constexpr(Enriched&&Rank==2){
            const int initial=total;
            if constexpr(std::is_same_v<Learn,std::nullptr_t>)
                total=overlaps(nr,total,nullptr);
            else{
                total=overlaps(nr,total,[&](int i,int j,const uint8_t* w,int len){
                    return learn(order[i],order[j],w,len);
                });
                if(total<0)return true;
            }
            added+=total-initial;
        }
        if constexpr(Short){
            int b=0;
            // Both markers are nontrivial here. More occurrences give
            // more chances to complete a join from the initial loop.
            if constexpr(Rank==2&&!std::is_same_v<Learn,std::nullptr_t>){
                int votes=0;
                for(int j=0;j<nr;++j)
                    for(int i=0;i<rel[j].size;++i)votes+=(rel[j].w[i]&2)-1;
                if(votes>0)b=2;
            }
            if constexpr(Nielsen){
                int votes[Rank]={};
                for(int j=0;j<nr;++j)
                    for(int i=0;i<rel[j].size;++i)++votes[rel[j].w[i]/2];
                int best=-1;
                for(int i=0;i<Rank;++i)if((Rank==2||!(changed&(1u<<i)))&&votes[i]>best){
                    b=i*2;best=votes[i];
                }
            }
            return prove<true,Enriched>(b,nr,total);
        }
        for(int mark=0;mark<Degree;mark+=2)if(prove<false>(mark,nr,total))return true;
        return false;
    }
    template<class Word>
    bool quick(const std::vector<Word>& R,int cap){
        return solve<true,true>(R.data(),int(R.size()),cap,true);
    }
    template<class Word>
    bool run(const std::vector<Word>& R,int cap,bool rotate=false){
        return solve<false>(R.data(),int(R.size()),cap,rotate);
    }
    template<class Word>
    bool trial(const Word* R,int count,Word extra,bool enriched=false){
        if(count<Rank||count>7)return false;
        Word rels[8];
        std::copy_n(R,count,rels);
        rels[count]=extra;
        if(enriched)return solve<true,true>(rels,count+1,Max,true);
        return solve<true>(rels,count+1,Max,true);
    }
};
using TailCosets=TrialTable<2,2560>;
} // namespace kap
