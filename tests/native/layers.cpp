#include "layers.hpp"
#include "siblings.hpp"
#include "map_state.hpp"
#include <cassert>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>
using L=kap::Layers;
using W=std::vector<int32_t>;
static kap::Word view(const W& w){return {w.data(),int(w.size())};}
static void charts(){
    std::mt19937 rnd(57293);
    for(int trial=0;trial<48000;++trial){
        int x=1+rnd()%63,y=1+rnd()%63;
        if(x==y)y=x%63+1;
        const bool flip=trial%2;
        int a=trial&2?-x:x,b=trial&4?-y:y;
        W eq{a,b,-a,flip?b:-b};
        int r=trial/8%4;
        std::rotate(eq.begin(),eq.begin()+r,eq.end());
        L::Chart ch;kap::Collect c;
        assert(ch.parse(view(eq))&&ch.flip==flip&&ch.exact()==flip);
        assert(c.parse(view(eq))&&c.invert==flip);
        W w;
        int u=0,v=0;
        for(int i=0,end=rnd()%53;i<end;++i){
            int d=(rnd()%2?1:-1);
            if(rnd()%2){w.push_back(x*d);v+=d;}
            else {w.push_back(y*d);u+=flip&&v%2?-d:d;}
        }
        auto check=[&](const W& t){
            L::Point g,h,k;
            int s=rnd()%(t.size()+1);
            assert(ch.decode(view(t),g));
            assert(g.a==(ch.x==x?u:v)&&g.b==(ch.x==x?v:u));
            assert(ch.decode(view(W(t.begin(),t.begin()+s)),h));
            assert(ch.decode(view(W(t.begin()+s,t.end())),k));
            assert(h.mul(k,flip)==g);
        };
        check(w);W z;
        c.normal(view(w),[&](int t){z.push_back(t);});
        check(z);
        assert(z.size()<=w.size());
    }
    // Independent check using cyclically balanced binary words.
    int accepted=0;
    for(int n=3;n<=14;++n)for(int m=0;m<(1<<n);m++){
        W w(n);
        int q=0;
        for(int j=0;j<n;j++){bool bit=(m>>j)&1;w[j]=bit?17:-59;q+=bit;}
        bool expected=std::gcd(q,n)==1;
        for(int k=1;expected&&k<n;++k){
            int lo=n,hi=0;
            for(int i=0;i<n;++i){
                int s=0;
                for(int l=0;l<k;l++)s+=w[(i+l)%n]==17;
                lo=std::min(lo,s);hi=std::max(hi,s);
            }
            expected=hi-lo<=1;
        }
        L::Chart c;
        assert(c.primitive(view(w))==expected);
        if(expected){
            L::Point h;
            assert(c.exact()&&c.decode(view(w),h)&&!h.a&&!h.b);
            assert(std::gcd(std::abs(c.sx),std::abs(c.sy))==1);
            ++accepted;
        }
    }
    std::cout<<"group charts 48000, primitive words "<<accepted<<"\n";
}
static void odd(){
    for(int p=1;p<=8;p++)for(int q=1;q<=9;q++)
    for(int r=1;r<=9;r++)for(int s=1;s<=10;s++){
        int most=0;
        for(int i=0;i<r;++i)for(int j=0;j<s;++j){
            int cells=0;
            for(int a=0;a<p+r;++a)for(int b=0;b<q+s;++b)
                cells+=(a>=p||b>=q)&&((a<p+i)==(b<q+j));
            most=std::max(most,cells);
        }
        assert(L::capacity(p,q,r,s)==most);
    }
    // 5x5 distinct products in a Klein subgroup. With one outsider
    // on either side only one extra cell could land in the subgroup.
    kap::Engine::Basis b;b.r=4;b.n=b.k=6;
    std::vector<W> data;
    for(int x:{1,2})for(int i=0;i<5;i++)data.push_back(W(i,x));
    data.insert(data.begin()+5,W{3});
    data.push_back({4});data.push_back({2,1,-2,1});
    for(auto& w:data)b.words.push_back(view(w));
    L l;assert(l.reject(b,6,6)&&l.oddProofs==1);
    data.back()[3]=-1; // Commutation alone does not give independence.
    L h;assert(!h.reject(b,6,6)&&h.oddProofs==0);
}
static void siblings(){
    kap::Siblings t;
    std::vector<int32_t> star;
    for(int i=0;i<64;i++)
        star.insert(star.end(),{0,i==0||i==2?1:i==1?2:i,i,i?0:1});
    t.init(64,star.data());
    assert(t.movable==~uint64_t(7));
    std::mt19937_64 rnd(3010);
    for(int z=0;z<30000;++z){
        int u=rnd()%64,p=rnd()%64,j=rnd()%64,q=rnd()%64;
        auto free=t.fix(rnd()&t.movable,u,p);
        bool earlier=false;
        for(int i=3;i<64;i++)if(free>>i&1){
            auto swap=[&](int a,int b){return a==i?b:a==b?i:a;};
            for(int k=3;k<i;++k)if(free>>k&1)
                earlier|=swap(j,k)*64+swap(q,k)<j*64+q;
        }
        assert(t.earlier(free,j,q)==earlier);
    }
    std::cout<<"odd capacities and 30000 stabilizer checks OK\n";
}
// No previously illegal edge may become legal by adding a disjoint
// edge. Track every possible pair, including unused columns.
static void availability(){
    std::mt19937 rnd(40815);
    int edges=0;uint64_t tests=0;
    for(int round=0;round<240;++round){
        int n=3+rnd()%10,m=n+(round%2?rnd()%9:0);
        kap::MapState s(n,m);
        for(int p=0;p<n;++p)s.add(0,1+p%(m-1),p,(p+1)%n);
        s.seal();
        std::vector<uint8_t> never(n*m*n*m);
        for(int z=0;z<80;++z){
            int left=-1,right=-1,found=0;
            for(int i=1;i<m;++i)for(int j=i+1;j<m;++j)
            for(int p=0;p<n;++p)for(int q=0;q<n;++q){
                int a=i*n+p,b=j*n+q;
                if(p==q||s.target[a]>=0||s.target[b]>=0)continue;
                ++tests;
                if(!s.fits(i,j,p,q)){never[a*n*m+b]=1;continue;}
                assert(!never[a*n*m+b]);
                if(rnd()%++found==0){left=a;right=b;}
            }
            if(!found)break;
            s.add(left/n,right/n,left%n,right%n);
            ++edges;
        }
    }
    assert(edges>500&&tests>100000);
    std::cout<<"monotone availability "<<edges<<" edges, "<<tests<<" checks\n";
}
int main(){charts();odd();siblings();availability();}
