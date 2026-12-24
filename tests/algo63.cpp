#include "charts.hpp"
#include "shifts.hpp"
#include "polynomial.hpp"
#include "aliases.hpp"
#include "differences.hpp"
#include "tail_cosets.hpp"
#include <cassert>
#include <iostream>
#include <random>
using namespace kap;
using Vec=std::vector<int>;

// Independent free-word operations, with signed letters 1,2,3.
static Vec moveLetter(const Vec& w,int a,int b){
    Vec out;
    auto put=[&](int c){
        if(!out.empty()&&out.back()==-c)out.pop_back();
        else out.push_back(c);
    };
    for(int x:w){
        if(x==-a)put(-b);
        put(x);
        if(x==a)put(b);
    }
    return out;
}
static Vec reduce(Vec x){
    while(x.size()>=2&&x.front()==-x.back()){x.pop_back();x.erase(x.begin());}
    for(size_t p=1;p*2<=x.size();++p){
        if(x.size()%p)continue;
        bool repeat=true;
        for(size_t i=p;i<x.size();++i)if(x[i]!=x[i%p])repeat=false;
        if(repeat){x.resize(p);break;}
    }
    return x;
}
static int letter(int i){return (i&1?-1:1)*(1+i/2);}
template<int Rank> static void nielsen(){
    TrialTable<Rank,256> table;
    std::mt19937 rng(6245);
    int moves=0;
    for(int run=0;run<4000;run++){
        int n=1+rng()%8;
        Vec words[8];
        for(int i=0;i<n;++i){
            auto& w=words[i];
            int len=2+rng()%63;
            while(int(w.size())<len){
                int x=letter(rng()%(2*Rank));
                if(!w.empty()&&(w.back()==-x||(int(w.size())+1==len&&w.front()==-x)))continue;
                table.rel[i].w[w.size()]=2*(std::abs(x)-1)+(x<0);
                w.push_back(x);
            }
            table.rel[i].size=len;
        }
        unsigned touched=0;
        auto changed=table.nielsen(n,[&](int u,int v){
            ++moves;
            int a=letter(u),b=letter(v);
            assert(std::abs(a)!=std::abs(b));
            touched|=1u<<(std::abs(a)-1);
            for(int i=0;i<n;++i){
                auto tmp=moveLetter(words[i],a,b);
                assert(moveLetter(tmp,a,-b)==words[i]);
                words[i]=reduce(tmp);
                assert(int(words[i].size())==table.rel[i].size);
                for(size_t j=0;j<words[i].size();j++)assert(words[i][j]==letter(table.rel[i].w[j]));
            }
        });
        assert(changed==touched&&changed!=7);
    }
    assert(moves>100);
    // All relations hold for distinct nonzero integer labels.
    // No marker can have finite order or finite cyclic index in the free abelian image.
    Vec eq[8];
    Word rel[8];
    for(int run=0;run<1000;run++){
        for(int i=0;i<8;i++){
            int a=letter(rng()%(2*Rank)),b=letter(rng()%(2*Rank));
            int k=1+rng()%14;
            eq[i].clear();
            for(int j=0;j<k;j++)eq[i].push_back(a);
            eq[i].push_back(b);
            for(int j=0;j<k;j++)eq[i].push_back(-a);
            eq[i].push_back(-b);
            rel[i]={eq[i].data(),int(eq[i].size())};
        }
        assert((!table.template solve<true,true,true>(rel,8,256,true)));
    }
    std::cout<<"Rank "<<Rank<<", "<<moves<<" Nielsen moves verified\n";
}
static int exact(const Matching63& g,unsigned set){
    if(!set)return 0;
    int i=Matching63::first(set);
    set&=set-1;
    int best=exact(g,set);
    for(unsigned y=g.adj[i]&set;y;y&=y-1)
        best=std::max(best,2+exact(g,set & ~(y&-y)));
    return best;
}
static void graphs(){
    assert(Matching63::all(32)==~0u);
    for(int n=1;n<=6;n++)for(int code=0;code<(1<<(n*(n-1)/2));++code){
        Matching63 g;
        int bit=0;
        for(int i=1;i<n;i++)for(int j=0;j<i;j++)
            if((code>>bit++)&1)g.add((1u<<i)|(1u<<j));
        unsigned left=Matching63::all(n);
        int k=exact(g,left);
        assert(g.capacity(left)>=k&&!g.shortfall(left,k));
    }
    for(int mask=0;mask<65536;mask++){
        Matching63 g;
        int perm[]={0,1,2,3};
        for(int i=0;i<4;i++)g.adj[i]=(mask>>(4*i))&15;
        bool found=false;
        do{
            bool compatible=true;
            for(int i=0;i<4;i++)if(!(g.adj[i]&(1u<<perm[i])))compatible=false;
            found|=compatible;
        }while(std::next_permutation(perm,perm+4));
        assert(g.perfect(4)==found);
    }
    for(int n=3;n<=32;n++){
        Matching63 g;
        for(int i=0;i<n;i++)g.adj[i]=1u<<i;
        assert(g.perfect(n));
        g.adj[1]=1;
        assert(!g.perfect(n));
    }
    assert(Coverage::quota(6,10,1)==6);
    assert(Coverage::quota(6,10,2)==3);
    assert(Coverage::quota(9,24,2)==2);
    Coverage proof(true);
    assert(proof.vacancies(6,10,8,22)&&!proof.vacancies(6,10,8,21));
}
static void wide(){
    auto aliases=std::make_unique<Aliases>();
    for(int n:{16,17,30,64,100,128}){
        std::vector<uint16_t> next(3*n);
        std::iota(next.begin(),next.end(),0);
        // All choices together can form one directed n-cycle with a
        // single neighbour column. The third column is an alternative
        // for the first row only, and cannot improve the score.
        for(int p=0;p<n-1;p++)std::swap(next[p],next[n+p+1]);
        std::swap(next[0],next[2*n+3]);
        auto before=next;
        int score=28*(n-1)+6;
        assert(aliases->inherited(n,n,3,n-1,n,next.data(),score-1));
        assert(!aliases->inherited(n,n,3,n-1,n,next.data(),score));
        assert(next==before);
    }
}
static void overlays(){
    std::mt19937 rnd(35);
    auto a=std::make_unique<Aliases>(),b=std::make_unique<Aliases>();
    for(int n:{4,8,17,32})for(int run=0;run<400;run++){
        int m=n+2;
        Vec pos(n+m),pairs,extra(n*m,-1),diff(n*m,-1);
        std::vector<Word> words;
        for(int i=0;i<n+m;++i){
            pos[i]=i+1;
            words.push_back({pos.data()+i,1});
        }
        for(int i=0;i<n;++i)pairs.insert(pairs.end(),{0,1+i,i,(i+1)%n});
        for(int i=0;i<5;i++){
            extra[rnd()%(n*m)]=rnd()%(n*m);
            diff[rnd()%(n*m)]=rnd()%(n*m);
        }
        std::vector<uint16_t> first,second;
        auto initial=[&](Aliases& test,const int *d,std::vector<uint16_t>& out){
            return test.prune(n,m,m,words.data(),words.data()+n,pairs.data(),n,100000,extra.data(),d,&out);
        };
        if(initial(*a,nullptr,first))continue;
        bool hit=a->append(m,diff.data(),&first);
        assert(hit==initial(*b,diff.data(),second));
        if(!hit)assert(first==second);
    }
}
static void charts(){
    Charts checker;
    Charts::Prefix prefix;
    Engine::Basis b;b.r=2;
    std::mt19937 rnd(4110);
    Vec words[16];
    for(int t=0;t<20000;t++){
        while(b.words.size()>13||(!b.words.empty()&&rnd()%4==0)){
            b.words.pop_back();
            prefix.rewind(int(b.words.size()));
        }
        Vec& w=words[b.words.size()];
        w.clear();
        int len=1+rnd()%40;
        while(int(w.size())<len){
            int i=letter(rnd()%4);
            if(!w.empty()&&(w.back()==-i||(int(w.size())+1==len&&w.front()==-i)))continue;
            w.push_back(i);
        }
        Word u{w.data(),len};
        assert(checker.reject(b,u,&prefix)==checker.reject(b,u));
        if(rnd()%2)b.words.push_back(u);
    }
}
// Exhaustive geometric model with real MapState::fits. Algebraic
// filters are deliberately absent. Trace each full matching in the
// deferred order, renaming virgin columns at their first encounter.
static void deferredModel(){
    constexpr int n=3,m=8,k=4;
    int mate[n*m];
    std::fill_n(mate,n*m,-1);
    MapState state(n,m);
    state.rank=10000;
    for(int p=0;p<n;p++){
        int y=n*(p+1)+(p+1)%n;
        state.add(0,p+1,p,y%n);
        mate[p]=y;mate[y]=p;
    }
    auto trace=state;
    int total=0,noOld=0,hidden=0;
    auto replay=[&](bool reverse){
        int list[n*m],label[m],pending[m],width=k,end=0;
        std::fill_n(label,m,-1);
        std::fill_n(pending,m,-1);
        for(int i=0;i<k;i++)label[i]=i;
        for(int i=n;i<n*k;i++)if(mate[i]>=n)list[end++]=i;
        assert(end==6);
        if(reverse)std::reverse(list,list+end);
        auto fits=[&](int x){
            int y=mate[x];
            return trace.fits(label[x/n],label[y/n],x%n,y%n);
        };
        Vec edges;
        auto put=[&](int x){
            assert(fits(x));
            trace.add(label[x/n],label[mate[x]/n],x%n,mate[x]%n);
            edges.push_back(x);
        };
        for(int i=0;i<end;i++){
            int x=list[i];
            if(x<0)continue;
            int y=mate[x],c=y/n;
            if(label[c]<0){
                label[c]=width++;
                pending[c]=x;
            }else if(pending[c]>=0){
                int z=pending[c],s=mate[z]%n,r=y%n;
                assert(z/n!=x/n&&s!=r&&fits(z)&&fits(x));
                put(z);put(x);
                pending[c]=-1;
                list[end++]=c*n+3-s-r;
            }else{
                int j=i+1;
                while(j<end&&list[j]!=y)++j;
                assert(j<end);
                list[j]=-1;
                put(x);
            }
        }
        if(edges.size()<9)++hidden;
        while(!edges.empty()){
            int x=edges.back();edges.pop_back();
            trace.remove(label[x/n],label[mate[x]/n],x%n,mate[x]%n);
        }
    };
    auto enumerate=[&](auto&& self,int x)->void{
        while(x<n*m&&mate[x]>=0)++x;
        if(x==n*m){
            ++total;
            for(int i=k;i<m;i++)if(mate[i*n]>=n*k&&mate[i*n+1]>=n*k&&mate[i*n+2]>=n*k){++noOld;break;}
            replay(false);replay(true);
            return;
        }
        for(int y=x+1;y<n*m;y++){
            if(mate[y]>=0||x/n==y/n||x%n==y%n||!state.fits(x/n,y/n,x%n,y%n))continue;
            mate[x]=y;mate[y]=x;
            state.add(x/n,y/n,x%n,y%n);
            self(self,x+1);
            state.remove(x/n,y/n,x%n,y%n);
            mate[x]=mate[y]=-1;
        }
    };
    enumerate(enumerate,0);
    assert(total==168384&&noOld==75744&&hidden==217920);
    std::cout<<total<<" completions, "<<noOld<<" with a new column without old partners, "<<hidden<<" partial traces\n";
}
int main(){
    deferredModel();
    charts();
    overlays();
    wide();
    nielsen<2>();
    nielsen<3>();
    Polynomial poly;
#ifdef KAP_DISABLE_DOUBLE12
    constexpr bool extra=false;
#else
    constexpr bool extra=true;
#endif
    int gaps[]={0,1,6,9};
    assert(poly.bound(gaps,4,12)==extra);
    for(int s=3;s<=512;++s){
        assert(Chains63::twoCosets(s,12)==extra);
        assert(Chains63::twoCosets(s,11));
        assert(!Chains63::twoCosets(s,13));
    }
    for(bool outer:{false,true}){
        // 1, x, y, x^4, x^3 y (outer) or y x^3 (inner).
        Vec z{1,0,1,0,1,0,1,0,0,3};
        Vec w=!outer?Vec{1,0,1,0,1,0,2,0,0,4}:Vec{2,0,1,0,1,0,1,0,0,4};
        Word cycles[]={{z.data(),int(z.size())},{w.data(),int(w.size())}};
        Engine e;
        assert(!e.classifyBouquet(5,cycles,2)&&e.rank==2);
        assert(ShiftTest::left(5,12,1,e)==(extra&&outer));
        assert(!ShiftTest::reject(5,12,1,e));
    }
    int powers[]={0,1,6,7,9,10};
    assert(poly.bound(powers,6,11));
    int chain[]={3,6,9,12,15,18,21};
    assert(poly.bound(chain,7,16)&&!poly.bound(chain,7,18));
    assert(!Chains63::longPath(7,16));
    Chains63::Paths a,b;
    a.count=2;a.lengths[0]=3;a.lengths[1]=7;a.gcd=1;
    assert(Chains63::outer(10,11,a));
    assert(!Chains63::internal(10,11,a,b));
    assert(Chains63::outer(10,12,a));
    assert(!Chains63::internal(10,12,a,b));
    assert(Chains63::outer(10,13,a)); // (1+t) alpha already weighs at most four
    assert(!Chains63::outer(10,14,a));
    int wideGap[]={0,1,7,9,10,16};
    assert(poly.bound(wideGap,6,12)==extra);
    graphs();
    int32_t data[]={0,1,0,1, 0,1,1,2, 0,1,3,4};
    Differences raw,full(true);
    assert(!raw.check(5,12,2,data,3));
    assert(!full.check(5,12,2,data,2));
#ifdef KAP_DISABLE_DOUBLE12
    assert(!full.check(5,12,2,data,3));
#else
    assert(full.check(5,12,2,data,3)==3&&full.bySize());
    full.rewind(2);
    assert(!full.bySize()&&!full.check(5,12,2,data,2));
    assert(full.check(5,12,2,data,3)==3&&full.bySize());
#endif
    std::cout<<"Matching bounds and shift rollback verified\n";
}
