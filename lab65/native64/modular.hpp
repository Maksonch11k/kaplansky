#pragma once
#include "kap_engine.hpp"
#ifdef KAP_DERIVED_BOUNDS64
#include "chains63.hpp"
#endif
#include <algorithm>
#include <cstdlib>
#include <numeric>
namespace kap {
// Sufficient only. No result from this test belongs in a presentation-only
// memo: the proof uses the size or the coordinates of the row support.
struct Modular {
    static constexpr int limit=64;
    static int character(const Word w, bool descend=true){
        if(w.n<5||w.n>limit)return false;
        int32_t buf[2][limit*2];
        Word v=w;
        for(int iter=0;iter<=8;++iter){
            // A conjugated nonzero power of one generator equals another.
            int freq[3]={},exp[3]={},cross[3][2]={};
            for(int i=0;i<v.n;++i){
                const int a=v[i],b=v[i+1==v.n?0:i+1];
                ++freq[std::abs(a)];exp[std::abs(a)]+=a>0?1:-1;
                if(std::abs(a)!=std::abs(b)){
                    if(a>0)++cross[a][b<0];
                    if(b<0)++cross[-b][a>0];
                }
            }
            if(!exp[1]&&!exp[2])return false;
            for(int a:{1,2})if(freq[a]==2&&!exp[a]){
                int i=0;while(v[i]!=a)++i;
                int j=0;while(v[j]!=-a)++j;
                int d=std::abs(i-j);
                // v is cyclically reduced, so each gap is a nonempty
                // constant-sign run of the other generator.
                if(d>1&&d+1<v.n)return 2*d!=v.n?1:2;
            }
            if(!descend||iter==8)break;
            int x=0,y=0,gain=0;
            for(int a:{1,2})for(int sign=0;sign<2;++sign){
                int f=2*cross[a][sign]-freq[a];
                if(f>gain){gain=f;x=a;y=sign?3-a:a-3;}
            }
            if(!x)break;
            auto p=buf[iter&1];
            int len=0;
            auto put=[&](int a){
                if(len&&p[len-1]==-a)--len;
                else p[len++]=a;
            };
            for(int a:v){if(a==-x)put(-y);put(a);if(a==x)put(y);}
            while(len>=2&&p[0]==-p[len-1]){++p;len-=2;}
            if(len>=v.n||len<5)break;
            v={p,len};
        }
        return false;
    }
    static bool relation(const Word w,bool descend=true){
        return character(w,descend)==1;
    }
    static constexpr int maxRank=64, maxRules=32;
    static constexpr int unknown=100000;
#ifdef KAP_DERIVED_BOUNDS64
    // A nonconstant integer character on the row group has two different
    // extreme layers. Test only specified supports, never abstract relators.
    static bool layers64(int* grades,int n,int* cols,int k,int m,int lo,int hi){
        std::sort(grades,grades+n);
        int least=n;
        bool even=false;
        for(int i=0;i<n;){
            int j=i+1;
            while(j<n&&grades[j]==grades[i])++j;
            least=std::min(least,j-i);
            even|=(j-i)&1;
            i=j;
        }
        int L=Chains63::minimum(lo),H=Chains63::minimum(hi);
        if(m<std::max(L,H)||(even&&(m&1)))return true;
        L+=L&even;H+=H&even;
        if(!k)return false;
        std::sort(cols,cols+k);
        if(cols[0]==cols[k-1]){
            // Either every H-coset of B is homogeneous and each A-layer
            // annihilates all B, or some coset needs two extreme layers.
            if(least>=Chains63::minimum(m))return false;
            return m<std::min(L+std::max(k,H),H+std::max(k,L));
        }
        int required=0;
        for(int i=0;i<k;){
            int j=i+1;
            while(j<k&&cols[j]==cols[i])++j;
            int need=j-i;
            if(!i)need=std::max(need,L);
            if(j==k)need=std::max(need,H);
            required+=need+(need&even);
            i=j;
        }
        return required>m;
    }
#endif
    static bool extreme(const Engine& e,int n,const int* weights,int m=0){
        // A nonzero homomorphism on the row subgroup forces at least
        // three terms at each end of the grading.
        if(n<=5)return true;
#ifdef KAP_DERIVED_BOUNDS64
        // The unrounded support thresholds are nonincreasing. A bound for
        // an unknown smaller support must account for parity at size m-1.
        if(m>0&&n<2*std::min(Chains63::minimum(m),Chains63::minimum(m-1)))return true;
#endif
        Engine::Basis b;e.saveBasis(b);
        if(b.r!=e.rank||b.n!=n)return false;
        int hi=0,lo=0,nh=0,nl=0;
        int grades[128];
        if(n>128||b.k>128)return false;
        for(int i=0;i<n;++i){
            int d=0;
            for(int x:b.words[i]){
                if(x < -b.r||!x||x>b.r)return false;
                d+=(x>0?1:-1)*weights[std::abs(x)];
            }
            if(d>hi){nh=0;hi=d;}
            if(d<lo){nl=0;lo=d;}
            nh+=hi==d;nl+=lo==d;grades[i]=d;
        }
        if(nh<=2||nl<=2)return true;
        if(!m||m<b.k)return false;
        // Each extreme gives an actual zero product, even when beta
        // has just one nonempty layer. See proofs/SUPPORT_RU.md.
#ifdef KAP_DERIVED_BOUNDS64
        int cols[128];
        for(int i=0;i<b.k;++i){
            int d=0;
            for(int x:b.words[n+i]){
                if(x < -b.r||!x||x>b.r)return false;
                d+=(x>0?1:-1)*weights[std::abs(x)];
            }
            cols[i]=d;
        }
        return layers64(grades,n,cols,b.k,m,nl,nh);
#else
        auto minimum=[](int a){return a==3?19:a==4?14:std::max(3,16-a);};
        if(m<std::max(minimum(nh),minimum(nl)))return true;
        // Project H to the grading group. If alpha survives, every
        // homogeneous part of beta has even weight, separately in
        // each right H-coset. All active columns are in H itself.
        bool even=(nh&1)||(nl&1)||(n&1);
        if(!even){
            std::sort(grades,grades+n);
            for(int j=0;j<n;j+=2)if(grades[j]!=grades[j+1]){even=true;break;}
        }
        if(even&&(m&1))return true;
        for(int i=0;i<b.k;++i){
            int d=0;
            for(int x:b.words[n+i]){
                if(x < -b.r||!x||x>b.r)return false;
                d+=(x>0?1:-1)*weights[std::abs(x)];
            }
            grades[i]=d;
        }
        return missing(grades,b.k,even)>m-b.k;
#endif
    }
    static int missing(int* grades,int count,bool even){
        std::sort(grades,grades+count);
        int add=0;
        for(int i=0;i<count;){
            int j=i+1;
            while(j<count&&grades[j]==grades[i])++j;
            // Moving an extreme farther out costs a fresh layer of
            // size >=3, never less than completing the old one.
            int k=j-i;
            int need=even?(k&1):0;
            if((i==0||j==count)&&k+need<3)need=(even?4:3)-k;
            add+=need;i=j;
        }
        return add;
    }
    static bool inconsistent(const Engine& e,const int* weights,bool sign=false){
        for(Word v:e.R){
            int d=0;
            for(int x:v){
                int y=weights[std::abs(x)];
                if(y==unknown){d=0;break;}
                d+=(x>0?1:-1)*y;
            }
            if(sign?(d%2!=0):(d!=0))return true;
        }
        return false;
    }
    static bool parity(const Engine& e,int n,int m,const int* weights){
        if(!m||!((n|m)&1))return false;
        Engine::Basis b;e.saveBasis(b);
        if(b.r!=e.rank||b.n!=n||m<b.k)return false;
        if((n&1)&&b.k!=m)return false;
        // The odd support projects to a unit in F2[C2]. For the other
        // support, the number of terms in the nontrivial class is even.
        int first=n&1?n:0,last=n&1?n+b.k:n;
        int d=0;
        for(int i=first;i<last;i++)for(int x:b.words[i]){
            if(x < -b.r||!x||x>b.r)return false;
            d+=weights[std::abs(x)];
        }
        return d%2!=0;
    }
    static bool two(const Engine& e,int n,int m,bool descend){
        for(Word w:e.R){
            int kind=character(w,descend);
            if(!kind)continue;
            if(kind==1&&n<=5)return true;
            int weights[3]={};
            for(int x:w)weights[3-std::abs(x)]+=(x>0?1:-1)*(std::abs(x)==1?-1:1);
            if(kind==2){
                int g=std::gcd(weights[1],weights[2]);
                if(!g)continue;
                weights[1]/=g;weights[2]/=g;
                if(inconsistent(e,weights,true)||parity(e,n,m,weights))return true;
            }else if(inconsistent(e,weights)||extreme(e,n,weights,m))return true;
        }
        return false;
    }

    // A rule x y^p x^-1 = y^(+-q) uses absolute values p,q > 0.
    struct Rule{int x,y,p,q;bool reversing;};
    struct Rules{
        Rule entries[maxRules];
        int size=0;
        int core[maxRank+1];
        bool nonunit=false,reversing=false;
        void add(int x,int y,int p,int q,bool reverse=false){
            if(size==maxRules)return;
            entries[size++]={x,y,p,q,reverse};
            reversing|=reverse;
            nonunit|=p!=q;
        }
        void parse(Word w,int rank){
            if(w.n<2||w.n>limit)return;
            // Group a cyclically reduced word into maximal signed runs.
            int letter[5],len[5],used=0;
            for(int i=0;i<w.n;){
                if(used==5)return;
                int j=i+1;
                while(j<w.n&&w[j]==w[i])++j;
                letter[used]=w[i];len[used++]=j-i;i=j;
            }
            if(used>1&&letter[0]==letter[used-1])len[0]+=len[--used];
            if(used==2){
                int a=core[std::abs(letter[0])],b=core[std::abs(letter[1])];
                if(a!=b)for(int j=1;j<=rank;++j)if(core[j]==b)core[j]=a;
                return;
            }
            if(used!=4)return;
            for(int i=0;i<4;i++){
                int x=letter[i],j=(i+1)&3,k=(i+2)&3,l=(i+3)&3;
                if(x<0||letter[k]!=-x||len[i]!=1||len[k]!=1)continue;
                int y=std::abs(letter[j]);
                if(std::abs(letter[l])!=y)continue;
                add(x,y,len[j],len[l],letter[j]==letter[l]);
                if(len[j]==1&&len[l]==1)add(y,x,1,1);
            }
        }
        static int valuation(int x,int prime){
            int v=0;
            while(!(x%prime)){x/=prime;++v;}
            return v;
        }
        bool check(const Engine& e,int n,int m)const{
            if(reversing){
                for(int i=0;i<size;++i){
                    auto f=entries[i];
                    if(!f.reversing)continue;
                    int wt[maxRank+1],root=core[f.y];
                    for(int j=1;j<=e.rank;++j)wt[j]=core[j]==root?0:unknown;
                    for(int j=0;j<size;++j){
                        auto r=entries[j];
                        if(core[r.y]!=root)continue;
                        int d=r.reversing;
                        if(wt[r.x]!=unknown&&wt[r.x]!=d)return true;
                        wt[r.x]=d;
                    }
                    if(inconsistent(e,wt,true))return true;
                    bool all=true;
                    for(int j=1;j<=e.rank;++j)all&=wt[j]!=unknown;
                    if(all&&parity(e,n,m,wt))return true;
                }
            }
            if(!nonunit)return false;
            for(int i=0;i<size;++i){
                auto f=entries[i];
                if(f.p==f.q)continue;
                // The first differing prime valuation suffices.
                int prime=2;
                while(prime<=limit){
                    if(valuation(f.p,prime)!=valuation(f.q,prime))break;
                    ++prime;
                }
                if(prime>limit)continue;
                int wt[maxRank+1];
                int root=core[f.y];
                for(int j=1;j<=e.rank;++j)wt[j]=core[j]==root?0:unknown;
                for(int j=0;j<size;++j){
                    auto r=entries[j];
                    if(core[r.y]!=root)continue;
                    int d=valuation(r.q,prime)-valuation(r.p,prime);
                    if(wt[r.x]!=unknown&&wt[r.x]!=d)return true;
                    wt[r.x]=d;
                }
                // x y^p x^-1 = y^(+-p) implies [x^2,y^p]=1.
                // Thus an already defined modular value of y on the
                // class of x must vanish, even if p is larger than one.
                for(int j=0;j<size;++j){
                    auto r=entries[j];
                    if(r.p==r.q&&core[r.x]==root&&wt[r.y]!=unknown&&wt[r.y])return true;
                }
                if(inconsistent(e,wt))return true;
                bool all=true;
                for(int j=1;j<=e.rank;++j)all&=wt[j]!=unknown;
                if(all&&extreme(e,n,wt,m))return true;
            }
            return false;
        }
    };
    // Only on a connected column graph after a successful classify/extend.
    // In particular each dense generator still represents a nonidentity
    // normalized row. A standalone packed presentation has no such context.
    static bool proof(const Engine& e,int n,int m=0,bool descend=true){
        if(e.rank<2||e.rank>=n||e.rank>maxRank||e.R.empty())return false;
        if(e.rank==2)return two(e,n,m,descend);
        if(e.R.size()<2)return false;
        Rules r;
        for(int j=1;j<=e.rank;++j)r.core[j]=j;
        for(Word w:e.R)r.parse(w,e.rank);
        return r.check(e,n,m);
    }
};
}
