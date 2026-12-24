#include "kap_engine.hpp"
#include "shifts.hpp"
#include "coverage.hpp"
#include "charts.hpp"
#include "differences.hpp"
#include "polynomial.hpp"
#include <iostream>
#include <map>
#include <charconv>
#include <cstring>
#include <memory>
#include <string>
#include <numeric>
#include <ctime>
#include <cstdint>
using namespace std;
using P=pair<int,int>;
#include "queue.hpp"
#include "cycle5_id.hpp"
struct Solver {
    static constexpr int limit=66;
    int n,m,k,L,mode=1;
    uint64_t budget=0;
    uint64_t count=0,survived=0;
    vector<P> edges;
    struct Autom {int map[limit*2],have[limit];};
    vector<Autom> autom;
    map<P,int> index;
    int raw[4*limit]{},colour[2*limit]{},used[limit]{};
    uint64_t nodes[limit]{},unique[limit]{},ok[limit]{},eliminated[limit]{},byShift[limit]{},byProof[limit]{},byDouble[limit]{};
    kap::Engine g;kap::TailCosets table;kap::Coverage cover{true};kap::Polynomial poly;
    kap::Engine::Basis saved[limit];
    FILE* file=0;
    void init(){
        L=edges.size();
        if(k>9||n>16||L>=limit)abort();
        int a=1,j=0;
        for(auto [u,v]:edges){
            if(u>=a||v>a||u>=v||index.count({u,v}))abort();
            index[{u,v}]=j++;
            a=max(a,v+1);
        }
        if(a!=k)abort();
        vector<int> p(k);iota(p.begin(),p.end(),0);
        do{
            Autom op{};bool pass=true;int mx=-1;
            for(int i=0;i<L;i++){
                auto [u,v]=edges[i];int x=p[u],y=p[v];
                auto it=index.find(minmax(x,y));
                if(it==index.end()){pass=false;break;}
                int o=it->second;
                op.map[2*i]=2*o+(x>y);op.map[2*i+1]=2*o+(x<y);
                mx=max(mx,o);op.have[i]=mx;
            }
            if(pass&&!is_sorted(p.begin(),p.end()))autom.push_back(op);
        }while(next_permutation(p.begin(),p.end()));
    }
    bool earlier(int d) const{
        for(auto& a:autom){
            int next=0,p[16]{};
            for(int i=0;i<2*d;++i){
                int j=a.map[i];
                if(j>=2*d)break;
                int &z=p[colour[j]];if(!z)z=++next;
                if(z==colour[i]+1)continue;
                if(z<colour[i]+1)return true;
                break;
            }
        }
        return false;
    }
    bool repeat(int depth)const{
        auto A=g.rows();
        for(int i=0;i<depth;i++){
            int p=colour[2*i],q=colour[2*i+1];
            auto x=A[p],y=A[q];int l=0;
            while(l<x.n&&l<y.n&&x[l]==y[l])++l;
            int len=x.n+y.n-2*l;
            for(int r=0;r<n;r++)if(r!=p)for(int s=0;s<n;s++)if(s!=q&&s!=r){
                auto u=A[r],v=A[s];int h=0;
                if(u.n+v.n<len)continue;
                while(h<u.n&&h<v.n&&u[h]==v[h])++h;
                if(u.n+v.n-2*h!=len)continue;
                int j=0;
                while(j<len&&(j<x.n-l?-x[x.n-1-j]:y[2*l+j-x.n])==(j<u.n-h?-u[u.n-1-j]:v[2*h+j-u.n]))++j;
                if(j==len)return true;
            }
        }
        return false;
    }
    kap::TrialTable<2,7680> pairTable;
    kap::TrialTable<3,3072> tripleTable;
    kap::Charts charts;
    bool direct(const kap::Engine::Basis &base,int* e){
        int n=base.n,k=base.k,rank=base.r;
        if(!rank||rank>3||e[1]>=k)return false;
        int nr=base.words.size()-(n+k);
        if(nr<rank||nr>7)return false;
        auto w=base.words.data();
        if(rank==3){
            int marks=0;for(int i=0;i<n;++i){
                auto a=w[i];
                if(a.n==0)marks|=1;
                else if(a.n==1&&std::abs(a[0])<=3)marks|=1<<std::abs(a[0]);
            }
            if(marks!=15)return false;
        }
        auto A=w[e[2]],B=w[n+e[0]],C=w[e[3]],D=w[n+e[1]];
        if(A.n+B.n+C.n+D.n>96)return false;
        kap::Charts::Pair pair;
        for(int x:A)pair.push(x);
        for(int x:B)pair.push(x);
        for(int i=D.n;i;)pair.push(-D[--i]);
        for(int i=C.n;i;)pair.push(-C[--i]);
        auto U=pair.value();if(!U.n)return false;
        if(rank==2&&charts.reject(base,U))return true;
        if(U.n>64)return false;
        return rank==2?pairTable.trial(w+n+k,nr,U,true):tripleTable.trial(w+n+k,nr,U,true);
    }
    kap::Differences diff{true};
    // Exact successful presentations only. A hash collision never validates a proof.
    struct Slot { uint64_t hash=0;string proof; };
    vector<Slot> memo=vector<Slot>(1<<17);
    uint64_t attempt=0,hits=0;
    // Disable proof reuse at compile time for exact counter comparisons.
#ifdef CYCLES64_NO_MEMO
    static constexpr bool memoEnabled=false;
#else
    static constexpr bool memoEnabled=true;
#endif
    // Distinct from the positive proof cache: a miss of bounded HLT
    // can never eliminate a branch. Reuse only a completed zero result
    // for the same ordered spelling and the same fixed check below.
    struct Miss {
        static constexpr int limit=128, bits=14;
        uint8_t bytes[limit];
        int size=0;
    };
    unique_ptr<Miss[]> negative;
    bool certificateAfterMiss(){
        auto test=[&](){return g.certificate(true,&table,2560,true,true);};
        if(g.rank!=2||g.R.empty())return test()>0;
        Miss key;
        uint64_t hash=0;
        for(auto w:g.R){
            if(w.n<1||w.n>Miss::limit-key.size-1)return test()>0;
            key.bytes[key.size++]=uint8_t(w.n);
            hash=313*hash+w.n;
            for(int x:w){
                if(!x||x < -2||x>2)return test()>0;
                key.bytes[key.size++]=uint8_t(x+4);
                hash=17*hash+uint8_t(x+4);
            }
        }
        if(!negative)negative.reset(new Miss[1<<Miss::bits]);
        auto& slot=negative[(hash*0x9e3779b97f4a7c15ull)>>(64-Miss::bits)];
        if(slot.size==key.size&&!std::memcmp(slot.bytes,key.bytes,key.size))return false;
        int result=test();
        if(result==0){
            slot.size=key.size;
            std::memcpy(slot.bytes,key.bytes,key.size);
        }
        return result>0;
    }
    bool proof(){
        if(g.rank==2&&cover.rejects(g.R))return true;
        ++attempt;
        if(!memoEnabled||!(mode&64)||g.rank<2||g.rank>3||g.R.size()>8)
            return g.certificate(true,&table,2560,true,true)>0;
        if(g.rank==3){
            int marks=0;
            for(int i=0;i<n;++i){
                auto a=g.rows()[i];
                if(a.n==0)marks|=1;
                else if(a.n==1&&abs(a[0])<=3)marks|=1<<abs(a[0]);
            }
            if(marks!=15)return g.certificate(true,&table,2560,true,true)>0;
        }
        // Each component is a cyclic relator, independently invertible.
        string key;key.reserve(128);key.push_back(char(g.rank));
        for(auto w:g.R){
            if(w.n>96)return g.certificate(true,&table,2560,true,true)>0;
            int pos=0,sign=1;
            for(int j=0;j<w.n;++j)for(int s:{1,-1}){
                if(s*w[j]>sign*w[pos])continue;
                int a=j,b=pos;
                for(int l=0;l<w.n;l++){
                    int delta=s*w[a]-sign*w[b];
                    if(delta<0){sign=s;pos=j;break;}
                    if(delta>0)break;
                    a+=s;b+=sign;
                    if(a==w.n)a=0;else if(a<0)a=w.n-1;
                    if(b==w.n)b=0;else if(b<0)b=w.n-1;
                }
            }
            key.push_back(0);
            for(int j=0;j<w.n;j++){
                key.push_back(char(4+sign*w[pos]));
                pos+=sign;if(pos==w.n)pos=0;else if(pos<0)pos=w.n-1;
            }
        }
        uint64_t h=hash<string>{}(key);
        auto &slot=memo[h&(memo.size()-1)];
        if(slot.hash==h&&slot.proof==key){++hits;return true;}
        if(!certificateAfterMiss())return false;
        slot.hash=h;slot.proof=move(key);return true;
    }
    using U=__uint128_t;
    static int low(U x){return uint64_t(x)?__builtin_ctzll(uint64_t(x)):64+__builtin_ctzll(uint64_t(x>>64));}
    static int pop(U x){return __builtin_popcountll(uint64_t(x))+__builtin_popcountll(uint64_t(x>>64));}
    bool triEarlier()const{
        int p[]={0,1,2};
        while(next_permutation(p,p+3)){
            int labels[4]{},next=0;
            for(int i=0;i<6;++i){
                auto [a,b]=edges[i/2];if(i&1)swap(a,b);
                int u=p[a],v=p[b];
                int id=(u+v==1?0:u+v==2?1:2);
                auto& z=labels[colour[2*id+(u>v)]];
                if(!z)z=++next;
                if(z==1+colour[i])continue;
                if(z<1+colour[i])return true;
                break;
            }
        }
        return false;
    }
    bool earlierWitness(int d,int seen,int p)const{
        if(seen<3)return false;
        int available=15^used[edges[d].first];
        if(d==3||(m==14&&d==4))return p!=__builtin_ctz(available);
        if(m==15&&d==5)return __builtin_popcount(available&((1<<p)-1))>=2;
        return false;
    }
    int family=0;
    uint64_t byGraph=0;
    static int tagId(const string& s){
        const char* ids[]={"","0102120313","010212030434","010213230434","010212031434","01021203143545","01021323041545"};
        for(int i=1;i<=6;++i)if(s==ids[i])return i;
        return 0;
    }
    bool triangle(int a)const{
        for(auto q=adj[a];q;q&=q-1)if(adj[__builtin_ctzll(q)]&adj[a])return true;
        return false;
    }
    bool prior(int i,int j,int second)const{
        if(family<2)return false;
        int other=second>=0?second/n:j;
        if(family==5){
            auto u=(adj[0]|adj[1]|adj[2])&~7ull;
            if(second>=0){
                if((i<3&&other<3)||(i<3&&(u>>other&1))||(other<3&&(u>>i&1)))return true;
            }else{
                if((u>>i&1)&&(u>>j&1))return true;
                if(i<3&&((u>>j&1)||(u&adj[j])))return true;
                if(j<3&&((u>>i&1)||(u&adj[i])))return true;
            }
        }
        if(second>=0)return family>=4&&__builtin_popcountll(adj[i]&adj[other])>=2;
        uint64_t common=adj[i]&adj[j];
        if(common){
            if(family==6||__builtin_popcountll(common)>=2)return true;
            int k=__builtin_ctzll(common);
            if(family>=3){if(triangle(i)||triangle(j)||triangle(k))return true;}
            else if((adj[i]&adj[k])||(adj[j]&adj[k]))return true;
        }
        if(family>=4){
            for(auto q=adj[i];q;q&=q-1)
                if(__builtin_popcountll(adj[__builtin_ctzll(q)]&adj[j])>=2)return true;
            for(auto q=adj[j];q;q&=q-1)
                if(__builtin_popcountll(adj[__builtin_ctzll(q)]&adj[i])>=2)return true;
        }
        return false;
    }
    // Marks of arcs are defined only when the corresponding adj bit is set.
    unsigned char arc[limit][limit]{};
    const uint16_t *orbit=nullptr;
    int startCode=0;
    // Opposite orientation reverses bit indices about an even
    // position. Odd S3 permutations complement all signs.
    static const uint16_t* codes(int g){
        struct All {
            uint16_t cells[87381]{};
            All(){
                for(int g=3;g<=8;++g){
                    int len=2*g, mask=(1<<len)-1;
                    auto *a=cells+mask/3;
                    for(int i=1;i<=mask;++i)if(!a[i]){
                        int r=0;
                        for(int b=0;b<len;b++)r|=((i>>b)&1)<<((len-b)%len);
                        for(int v:{i,r})for(int j=0;j<g;++j){
                            a[v]=a[mask^v]=i;
                            v=((v<<2)&mask)|(v>>(len-2));
                        }
                    }
                    a[0]=a[mask]=0;
                    // Priority only. Lower scores go first, ties retained.
                    // Measured on 3x26. Any fixed order is valid, including
                    // ties at zero for every code outside the list.
                    if(g==5){
                        static constexpr uint16_t preference[]={
                            167, 179, 91, 5, 3, 10, 107, 151, 103, 55, 34, 31, 17, 87, 59, 9, 93, 47
                        };
                        uint16_t position[1<<10]{};
                        int j=1;
                        for(auto code:preference)position[code]=j++;
                        for(int i=0;i<=mask;i++)a[i]=position[a[i]];
                    }
                    if(g==6){
                        static constexpr uint16_t preference[]={
                            11, 13, 21, 42, 427, 679, 691, 717, 347, 599, 215, 359, 41, 19, 407, 343,
                            38, 423, 311, 138, 111, 187, 221, 663, 7, 175, 35, 119, 619, 363, 411, 605,
                            231, 237, 603, 365, 667, 67, 159, 685, 69, 131, 133, 14, 95, 73, 235, 161,
                            37, 219, 49, 238, 145, 137, 349, 207, 183, 189, 693, 615, 315, 567, 546,
                            371, 146, 273, 63
                        };
                        uint16_t position[1<<12]{};
                        int j=1;
                        for(auto code:preference)position[code]=j++;
                        for(int i=0;i<=mask;i++)a[i]=position[a[i]];
                    }
                    if(g==7){
                        static constexpr uint16_t preference[]={
                            1, 2, 43, 51, 53, 85, 170, 1707, 1735, 1831, 2727, 2763, 2867, 2391, 2459,
                            1479, 2733, 1367, 2739, 2765, 1371, 549, 673, 2715, 911, 531, 1639, 277,
                            2471, 2861, 581, 623, 251, 1373, 169, 941, 687, 733, 154, 701, 1691, 609,
                            1451, 2411, 379, 27, 695, 554, 1623, 149, 593, 77, 2771, 525, 142, 57, 855,
                            415, 939, 263, 637, 2741, 431, 2475, 166, 325, 439, 815, 15, 267, 291, 351,
                            885, 533, 135, 323, 83, 71, 1459, 1335, 2667, 671, 1591, 201, 2419, 749,
                            197, 883, 225, 594, 239, 127, 562, 755, 275, 949, 1703, 699, 719, 942, 147,
                            561, 553, 1431, 547, 1643, 649, 150, 657, 2711, 1453, 2663, 550, 247, 823,
                            1093, 1387, 165, 209, 281, 223, 2397, 886, 75, 526, 269, 2647, 153, 727,
                            631, 39, 141, 747, 443, 45, 923, 871, 1383, 2455, 785, 585, 293, 947, 878,
                            1239, 2651, 1097, 827, 1389, 1651, 1395, 191, 297, 367, 2395, 635, 1447, 54,
                            579, 1211, 523, 582, 1243, 387, 2407, 847, 935, 875, 1397, 2267, 23, 1259,
                            2185, 1435, 877, 1627, 953, 586, 859, 643, 607, 861, 1491, 46, 1437, 743,
                            139, 645, 650, 195, 2413, 1255, 198, 1687, 750, 1143, 731, 163, 1483, 1245,
                            919, 1207, 471, 925, 99, 177, 463, 375, 2231, 2653, 2186, 381, 799, 2263,
                            1161
                        };
                        uint16_t position[1<<14]{};
                        int j=1;
                        for(auto code:preference)position[code]=j++;
                        for(int i=0;i<=mask;i++)a[i]=position[a[i]];
                    }
                }
            }
        };
        static const All all;
        return all.cells+((1<<(2*g))-1)/3;
    }
    static int turn(int a,int b){return b==a+1||a==b+2;}
    void startCycle(){
        orbit=nullptr;
#if !defined(TINY_LAB) && !defined(CYCLES64_NO_ORDER) && !defined(CYCLES64_WITH_PENTAGONS)
        if(n!=3||girth<4||girth>8||L!=girth||!(mode&65536))return;
        orbit=codes(girth);
        int bits=0;
        for(int i=0;i<girth;++i){
            int j=(i+1)%girth;
            bits=bits*2+turn(arc[i][j],arc[j][i]);
            bits=bits*2+turn(arc[j][i],arc[j][(j+1)%girth]);
        }
        startCode=orbit[bits];
#endif
    }
    // Pivot i is endpoint zero. Before adding i-j the distance j->i
    // is at least g-1. Thus every path of length g-1 descends exactly
    // one old BFS layer per step, including a fresh j of degree one.
    bool earlierCycle(const uint64_t* layer,int d,int j,int firstMark,int lastMark,int bits)const{
        for(auto mask=adj[j]&layer[d-1];mask;mask&=mask-1){
            int k=__builtin_ctzll(mask);
            int u=arc[j][k],v=arc[k][j];
            int b=4*bits+2*turn(lastMark,u)+turn(u,v);
            if(d==1){
                int code=orbit[2*b+turn(v,firstMark)];
                if(code<startCode)return true;
            }else if(earlierCycle(layer,d-1,k,firstMark,v,b))return true;
        }
        return false;
    }
    int girth=0;
    uint64_t adj[limit]{};
    bool tooShort(int i,int j)const{
        if(girth<4||!adj[j])return false;
        uint64_t layer=adj[i],seen=layer|(1ull<<i);
        for(int d=2;d<=girth-2&&layer;++d){
            uint64_t next=0;
            for(;layer;layer&=layer-1)next|=adj[__builtin_ctzll(layer)];
            if(next>>j&1)return true;
            layer=next&~seen;seen|=layer;
        }
        return false;
    }
    bool paused=false;
    uint64_t visits=0,open=0,reserve=0,single=0,share=0,first=0,last=0;
    int pivot(int d,U choices,bool parent){
        int x=low(choices);
        if(!parent||!(mode&2))return x;
        auto& b=saved[d-1]; if(!b.r)return x;
        auto w=b.words.data();int best=100000;
        for(;choices;choices&=choices-1){
            int z=low(choices);
            auto A=w[z%n],B=w[n+z/n]; int h=0;
            while(h<A.n&&h<B.n&&A[A.n-1-h]==-B[h])++h;
            int len=A.n+B.n-2*h;
            if(len<best){best=len;x=z;}
        }
        return x;
    }
    bool check(int d,int width,bool parent,int *e,bool& valid){
        if(budget&&count>=uint64_t(budget)){paused=true;return false;}
        ++count;++nodes[d];valid=false;
        if(mode&32)return true; // geometry-only test
        int w=max(width,e[1]+1);
        diff.rewind(d);
        if(!(mode&384)&&diff.check(n,m,w,raw,d+1)){++eliminated[d];return false;}
        if(parent&&(mode&4)&&direct(saved[d-1],e)){++byProof[d];return false;}
        int r=parent?g.extend(saved[d-1],e):-1;
        if(r<0)r=g.classify(n,w,raw,d+1);
        if(r>0&&r!=3){++eliminated[d];return false;}
        valid=r>=0;
        if(valid&&e[1]<width){
            if((g.rank==2&&poly.check(g.rows(),n,m))||kap::ShiftTest::reject(n,m,w,g)||kap::ShiftTest::left(n,m,w,g)){++byShift[d];return false;}
            if((mode&1)&&g.rank<n-1&&repeat(d+1)){++byDouble[d];return false;}
            if(r==3&&g.R.size()>=2&&proof()){++byProof[d];return false;}
        }
        if((mode&128)&&e[1]<width&&
           (n!=3||!(mode&8192)||d+2-w>=3)&&diff.check(n,m,w,raw,d+1)){++eliminated[d];return false;}
        if(valid){
            g.saveBasis(saved[d],true);
            if((mode&512)&&saved[d].r==2){
                auto& b=saved[d];
                for(int j=n+b.k;j<int(b.words.size());++j)
                    labels[d][j-n-b.k]=kap::Coverage::label(b.words[j]);
            }
        }
        ++ok[d];
        return true;
    }
    int labels[limit][limit]{};
    uint64_t pairs=0,skips=0;
    bool cheap(int d,int x,int y,int r=-1,int s=-1){
        ++pairs;
        auto& b=saved[d-1];if(b.r!=2)return false;
        auto w=b.words.data();
        kap::Charts::Pair pair;
        auto pos=[&](int i){for(int z:w[i])pair.push(z);};
        auto neg=[&](int i){auto a=w[i];for(int j=a.n;j;)pair.push(-a[--j]);};
        if(w[x%n].n+w[n+x/n].n+w[y%n].n+w[n+y/n].n+(r<0?0:w[r].n+w[s].n)>192)return false;
        pos(x%n);pos(n+x/n);neg(n+y/n);neg(y%n);
        if(r>=0){pos(s);neg(r);}
        auto word=pair.value();
        if(!word.n)return false;
        if(mode&1024){
            if(charts.reject(b,word)){++skips;return true;}
        }else{
            int id=kap::Coverage::label(word);
            if(!id){++skips;return true;}
            if(id==1)return false;
            for(int j=n+b.k;j<int(b.words.size());++j)
                if(!kap::Coverage::possible(id,labels[d-1][j-n-b.k])){++skips;return true;}
        }
        return false;
    }
    void add(int d,int w,U waiting,bool parent,int x,int y,int second=-1,const uint64_t *layers=nullptr){
        int i=x/n,j=y/n,p=x%n,q=y%n;
        if(i==j||p==q||(adj[i]>>j&1)||(!(mode&65536)&&tooShort(i,j)))return;
        if(family&&prior(i,j,second)){++byGraph;return;}
        int options=0;
        if((mode&512)&&parent){
            if(second>=0){
                for(int r=0;r<n;r++)if(r!=q&&r!=second%n&&!cheap(d,x,second,q,r))options|=1<<r;
                if(!options)return;
            }else if(j<w&&cheap(d,x,y))return;
        }else options=(1<<n)-1;
        if(layers&&orbit&&j<w&&earlierCycle(layers,girth-1,j,p,q,turn(p,q)))return;
        auto e=raw+4*d;
        e[0]=i;e[1]=j;e[2]=colour[2*d]=p;e[3]=colour[2*d+1]=q;
        bool valid;
        if(!check(d,w,parent,e,valid))return;
        used[i]|=1<<p;used[j]|=1<<q;
        arc[i][j]=p;arc[j][i]=q;adj[i]|=1ull<<j;adj[j]|=1ull<<i;
        if(second<0)grow(d+1,max(w,j+1),waiting,valid);
        else for(int r=0;r<n&&!paused;++r)if(r!=q&&(options>>r&1))
            add(d+1,w+1,waiting,valid,second,n*w+r,-1,layers);
        adj[i]^=1ull<<j;adj[j]^=1ull<<i;
        used[i]^=1<<p;used[j]^=1<<q;
    }
    int recent(int d,U waiting,bool parent){
        if(!parent||!(mode&6144))return low(waiting);
        if(mode&2048)return pivot(d,waiting,parent);
        int x=-1;for(;waiting;waiting&=waiting-1)x=low(waiting);
        return x;
    }

    Queue64* queue=nullptr;
    bool producer=false,replaying=false;
    uint64_t replayed=0,lastSent=0;
    void resume(const Prefix64& z){
        int w=1;
        bool parent=false;
        diff.rewind(0);
        std::fill_n(used,limit,0);
        std::fill_n(adj,limit,0);
        L=z.core;girth=z.girth;family=z.family;
        if(z.length<1||z.length>n*m/2||int(z.raw.size())!=4*z.length)
            throw runtime_error("invalid prefix");
        std::copy(z.raw.begin(),z.raw.end(),raw);
        for(int d=0;d<z.length;++d){
            int *e=raw+4*d;
            int i=e[0],j=e[1],p=e[2],q=e[3];
            if(i<0||i>=w||j<0||j>w||j>=m||j==i||p<0||p>=n||q<0||q>=n||p==q||
               (used[i]>>p&1)||(used[j]>>q&1)||(adj[i]>>j&1))throw runtime_error("invalid prefix edge");
            colour[2*d]=p;colour[2*d+1]=q;
            bool valid=false;
            ++replayed;
            if(!check(d,w,parent,e,valid)){
                if(paused)throw runtime_error("replay pause");
                return; // independent positive proof about this prefix
            }
            used[i]|=1<<p;used[j]|=1<<q;
            arc[i][j]=p;arc[j][i]=q;adj[i]|=1ull<<j;adj[j]|=1ull<<i;
            w=max(w,j+1);parent=valid;
        }
        startCycle();
        if(w!=z.width||pop(z.waiting)>m-w)throw runtime_error("invalid reserved cells");
        for(auto mask=z.waiting;mask;mask&=mask-1){
            auto u=low(mask);
            if(u>=w*n||(used[u/n]>>(u%n)&1))throw runtime_error("invalid cell");
        }
        lastSent=count;replaying=true;
        grow(z.length,w,z.waiting,parent);
    }
    void grow(int d,int w,U waiting,bool parent){
        if(queue){
            if(queue->failed.load(std::memory_order_relaxed)){paused=true;return;}
            // Once the producer has filled the queue it also computes locally.
            // Active workers donate a complete child when the queue drains.
            bool send=!replaying&&((producer&&d==L&&!waiting)||count-lastSent>=768);
            replaying=false;
            if(send&&queue->capacity()&&queue->offer(raw,d,w,girth,L,family,waiting)){
                lastSent=count;return;
            }
        }
        if(paused)return;
        ++visits;
        U free=0;
        for(int i=0;i<w;++i)free|=U(((1<<n)-1)^used[i])<<(n*i);
        U choices=free&~waiting;
        if(!free){
            if(w<m&&(m-w<=n||(n==4&&!(mode&32))))return; // another component needs >=5 columns. Algebraically each has >=14.
            if((mode&8192)&&n==3&&diff.check(n,m,w,raw,d))return;
            ++open;
            if(file&&fwrite(raw,sizeof(int),4*d,file)!=size_t(4*d))abort();
            return;
        }
        if(!choices){
            int y=recent(d,waiting,parent);
            ++single;
            for(int q=0;q<n&&!paused;++q)add(d,w,waiting^(U(1)<<y),parent,y,n*w+q);
            return;
        }
        int x=pivot(d,choices,parent);
        uint64_t blocked=0,shared=0,layers[8];
        if((mode&65536)&&girth>=4){
            uint64_t layer=1ull<<(x/n);
            layers[0]=blocked=layer;
            for(int step=1;step<=girth-2;++step){
                uint64_t next=0;
                for(;layer;layer&=layer-1)next|=adj[__builtin_ctzll(layer)];
                layers[step]=layer=next&~blocked;shared=blocked;blocked|=layer;
            }
        }
        for(auto mask=choices&~(U(1)<<x);mask&&!paused;mask&=mask-1){
            auto y=low(mask);
            if(!(blocked>>(y/n)&1))add(d,w,waiting,parent,x,y,-1,layers);
        }
        if(w==m||paused)return;
        if(mode&8){
            for(int q=0;q<n&&!paused;++q)add(d,w,waiting,parent,x,n*w+q);
            return;
        }
        for(auto mask=waiting;mask&&!paused;mask&=mask-1){
            int y=low(mask);
            if(x/n==y/n||(shared>>(y/n)&1))continue;
            ++share;
            for(int q=0;q<n&&!paused;++q)add(d,w,waiting^(U(1)<<y),parent,y,n*w+q,x,layers);
        }
        if(pop(waiting)<m-w){
            ++reserve;
            grow(d,w,waiting|(U(1)<<x),parent);
        }
    }

    void dfs(int d,int seen,int width,bool parent){
        if(paused)return;
        if(d==L){
            ++survived;
#if !defined(CYCLES64_WITH_PENTAGONS) && !defined(TINY_LAB)
            if(forbiddenCycle5(n,m,girth,d,raw))return;
#endif
            if(survived>first&&(!last||survived<=last)){
                if(mode&16){if(file&&fwrite(raw,sizeof(int),4*d,file)!=size_t(4*d))abort();}
                else {startCycle();grow(d,width,0,parent);}
            }
            return;
        }
        auto [i,j]=edges[d];int* e=raw+4*d;
        e[0]=i;e[1]=j;
        for(int p=0;p<min(n,seen+1);p++)if(!(used[i]>>p&1)){
            if(family==5&&earlierWitness(d,seen,p))continue;
            int a=max(seen,p+1);
            colour[2*d]=e[2]=p;
            for(int q=0;q<min(n,a+1);q++)if(q!=p&&!(used[j]>>q&1)){
                if(paused)return;
                colour[2*d+1]=e[3]=q;++nodes[d];
                if(family==5?(d==2&&triEarlier()):earlier(d+1))continue;
                ++unique[d];
                int w=max(width,j+1);
                bool valid;
                --nodes[d];
                if(!check(d,width,parent,e,valid))continue;
                arc[i][j]=p;arc[j][i]=q;adj[i]|=1ull<<j;adj[j]|=1ull<<i;
                used[i]|=1<<p;used[j]|=1<<q;
                dfs(d+1,max(a,q+1),w,valid);
                adj[i]^=1ull<<j;adj[j]^=1ull<<i;
                used[i]^=1<<p;used[j]^=1<<q;
            }
        }
    }
    void run(){
        init();double t=clock();
        dfs(0,0,1,false);
        cerr<<"k "<<k<<" L "<<L<<" aut "<<autom.size()+1<<" tested "<<count<<" left "<<survived<<" cpu "<<(clock()-t)/CLOCKS_PER_SEC<<" open "<<open<<" visits "<<visits<<" reserve "<<reserve<<" single "<<single<<" share "<<share<<" certify "<<attempt<<" hits "<<hits<<" pairs "<<pairs<<" skip "<<skips<<" done "<<!paused<<"\n";
        for(int i=0;i<L;i++){
           auto [a,b]=edges[i];
           cerr<<a<<b<<" "<<nodes[i]<<" canon "<<unique[i]<<" pass "<<ok[i]<<" group "<<eliminated[i]<<" shift "<<byShift[i]<<" repeat "<<byDouble[i]<<" HLT "<<byProof[i]<<"\n";
        }
    }
};
#ifdef TINY_LAB
static int laboratory(int argc,char**argv){
    auto s=make_unique<Solver>();s->n=4;s->m=15;
    if(argc<2)return 2;
    string tag=argv[1];
    if(tag.size()==2&&tag[0]=='c'&&tag[1]>='3'&&tag[1]<='9'){
        s->n=3;s->girth=tag[1]-48;s->m=argc>7?atoi(argv[7]):40;
        tag.clear();
        for(int i=1;i<s->girth;i++){tag+=char(47+i);tag+=char(48+i);}
        tag+='0';tag+=char(47+s->girth);
    }
    if(tag.empty()||tag.size()%2||tag.find_first_not_of("012345678")!=string::npos)return 2;
    for(int i=0;i<(int)tag.size();i+=2)s->edges.push_back({tag[i]-48,tag[i+1]-48});
    s->k=0;for(auto p:s->edges)s->k=max(s->k,p.second+1);
    s->budget=argc>2?atoi(argv[2]):0;
    if(argc>3)s->mode=atoi(argv[3]);
    if(argc>4&&string(argv[4])!="-"){s->file=fopen(argv[4],"wb");if(!s->file)return 2;}
    if(argc>5)s->first=atoi(argv[5]);
    if(argc>6)s->last=atoi(argv[6]);
    if(argc>7 && (s->mode&32))s->m=atoi(argv[7]);
    if(s->m<s->k||s->m>(s->n==3?42:15))return 2;
    s->run();
    if(s->file&&fclose(s->file))return 2;
    return s->paused?3:s->open?1:0;
}
#endif
static bool parseNumber(const char* x,uint64_t &v){
    const char* end=x+strlen(x);
    auto result=from_chars(x,end,v);
    return result.ec==errc{}&&result.ptr==end;
}
#include "parallel.hpp"
static int full(int argc,char**argv){
    uint64_t n=0,m=0,cap=0;
    auto unknown=[](const char* reason){
        cout<<"{\"status\":\"unknown\",\"reason\":\""<<reason<<"\"}\n";
        return 2;
    };
    const bool pool=argc==5&&string(argv[1])=="--parallel";
    if(argc!=5||(!pool&&string(argv[1])!="--full")||!parseNumber(argv[2],n)||
       !parseNumber(argv[3],m)||!parseNumber(argv[4],cap))
        return unknown("usage");
    if(!((n==3&&m>=4&&m<=42&&m%2==0)||(n==4&&(m==14||m==15))))
        return unknown("unsupported");
    vector<string> templates;
    if(n==3){
        // Moore bound for cubic girth g. m<=42 implies g<=8.
        for(int g=3;g<=8;++g){
#if !defined(CYCLES64_WITH_MOORE22) && !defined(CYCLES64_WITH_PENTAGONS) && !defined(TINY_LAB)
            // Cubic Moore 22: A^3+A^2-4A-2I=J. On the 21-dimensional
            // complement the irreducible cubic forces trace -7, not -3.
            if(m==22&&g==7)continue;
#endif
            int minimum=(2+(g&1))*((1<<(g/2))-1)+(g&1);
#ifndef CYCLES64_WITH_SQUARES
            if(g==4&&m<=40)continue; // CYCLE4_RU.md
#endif
            if(m>=uint64_t(minimum))templates.push_back("c"+to_string(g));
        }
    }else{
        templates={"0102120313","010212030434","010213230434",
                   "010212031434","01021203143545","01021323041545"};
    }
    if(pool){
        if(cap<2||cap>32)return unknown("worker count");
        return parallelRun(int(n),int(m),templates,int(cap));
    }
    auto started=clock();
    uint64_t checks=0,open=0,closed=0,pairs=0;
    bool paused=false;
    for(const string &tag:templates){
        if(cap&&checks>=cap){paused=true;break;}
        auto solver=make_unique<Solver>();
        auto &s=*solver;
        configure(s,int(n),int(m),tag);
        s.budget=cap?cap-checks:0;
        s.dfs(0,0,1,false);
        checks+=s.count;open+=s.open;pairs+=s.pairs;
        cerr<<"template "<<tag<<" checked "<<s.count<<" open "<<s.open
            <<" complete "<<!s.paused<<" elapsed "<<double(clock()-started)/CLOCKS_PER_SEC<<"\n";
        if(s.paused||s.open){paused=s.paused;break;}
        ++closed;
    }
    bool done=!paused&&!open&&closed==templates.size()&&closed;
    cout<<"{\"status\":\""<<(done?"excluded":"unknown")
        <<"\",\"n\":"<<n<<",\"m\":"<<m<<",\"templates\":"<<templates.size()
        <<",\"closed\":"<<closed<<",\"checks\":"<<checks<<",\"pairs\":"<<pairs
        <<",\"open\":"<<open<<",\"paused\":"<<(paused?"true":"false")
        <<",\"seconds\":"<<double(clock()-started)/CLOCKS_PER_SEC<<"}\n";
    return done?0:paused?3:1;
}
int main(int argc,char**argv){
    try{
#ifdef TINY_LAB
        if(argc>1&&string(argv[1])!="--full")return laboratory(argc,argv);
#endif
        return full(argc,argv);
    }catch(...){
        cout<<"{\"status\":\"unknown\",\"reason\":\"exception\"}\n";
        return 2;
    }
}
