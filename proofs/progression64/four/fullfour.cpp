#include "shift_witness.hpp"
#include <iostream>
#include <cassert>
#include <array>
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#ifdef NDEBUG
#error Assertions must be enabled
#endif
#include <map>
#include <vector>
#include <memory>
#include <cstring>
using namespace std;
using namespace chain_witness;
using U=uint32_t;
int bit(U u){assert(u);return __builtin_ctz(u);}
#include "base.hpp"
struct Four:Audit {
    struct Location {int i,a;};
    struct Map {uint8_t at[18];};
    int index,e,common;
    Location B[12],D[18];
    int nb,nd;
    U sources[4];
    int seq[18];
    long long nodes,maps;
    Contact edges[12];
    int input[4];
    bool read(){
        if(!(cin>>index))return false;
        int n,q;
        if(!(cin>>n>>q>>common))throw runtime_error("truncated profile");
        assert(n==4&&common>=3&&common<=8&&q>0);
        e=12-common;nb=nd=0;
        for(int i=0;i<4;i++){
            int v;
            if(!(cin>>v))throw runtime_error("missing block");
            assert(v>0&&v<(1<<17)&&(v&1));
            input[i]=v;sources[i]=0;
            for(U f=v;f;f&=f-1){
                assert(nb<12);sources[i]|=1u<<nb;B[nb++]={i,bit(f)};
            }
            for(U f=v^(v<<1)^(v<<2);f;f&=f-1){
                assert(nd<18);D[nd++]={i,bit(f)};
            }
        }
        assert(nb==12&&nd==2*e);
        for(int i=0;i<nd;i++)seq[i]=i;
        nodes=maps=0;
        return true;
    }
    // A disconnected graph has at least one empty cut. For each
    // colour keep its own least cut, fixing block 3 on side zero.
    map<int,vector<Map>> table;
    Map now;
    U avail[4];
    void rec(int d,int depth,int cut,U mask,U left,const State& st){
        nodes++;
        if(depth==e){
            for(int t=1;t<cut;t++){
                bool cross=false;
                for(int l=0;l<e;l++)if(((t>>edges[l].i)^(t>>edges[l].j))&1){cross=true;break;}
                if(!cross)return;
            }
            assert(st.source>=2);
            ++maps;
            table[mask].push_back(now);
            return;
        }
        if(d+e-depth>nd)return;
        int target=seq[d]; auto [j,b]=D[target];
        for(U f=avail[j]&left;f;f&=f-1){
            int z=bit(f);auto [i,a]=B[z];
            State state=st;
            Contact c{i,j,a,b};
            if(!state.append(edges,depth,c,true))continue;
            now.at[target]=z;
            edges[depth]=c;
            rec(d+1,depth+1,cut,mask|(1u<<target),left^(1u<<z),state);
        }
        now.at[target]=255;
        rec(d+1,depth,cut,mask,left,st);
    }
    long long joined=0;
    long long combines=0;
    struct Arc {int i,j; W a,b;};
    Arc arcs[18];
    W c[4],wbuf[18];
    int tot;
    [[noreturn]] void unknown(const char* reason){
        cerr<<"profile "<<index<<", combination "<<combines<<": "<<reason<<endl;
        throw runtime_error("unknown");
    }
    void word(W& w,int a,int s){
        w.n=0;if(s)w.put(s);
        while(a-->0)w.put(1);
    }
    void join(){
        int tree=0,mask=1;
        for(bool more=true;more;){
            more=false;
            for(int j=0;j<tot;j++){
                auto &e=arcs[j];
                if((mask>>e.i&1)==(mask>>e.j&1))continue;
                int u=e.i,v=e.j;W *a=&e.a,*b=&e.b;
                if(mask>>v&1){swap(u,v);swap(a,b);}
                W p;p.product(*a,c[u]);c[v].invprod(*b,p);
                mask|=1<<v;tree|=1<<j;more=true;
            }
        }
        if(mask!=15)unknown("disconnected union");
        for(int i=0;i<12;i++){
            W u;word(u,B[i].a,0);Atemp[i].product(u,c[B[i].i]);
            for(int j=0;j<i;j++)if(Atemp[i].equal(Atemp[j]))return;
        }
        int count=0;Word ws[20];
        for(int j=0;j<tot;j++)if(!(tree>>j&1)){
            auto &arc=arcs[j];W u,v;
            u.product(arc.a,c[arc.i]);v.product(arc.b,c[arc.j]);
            auto w=wbuf[j].relation(u,v);
            if(w.n)ws[count++]=w;
        }
        stable_sort(ws,ws+count,[](Word x,Word y){return x.n<y.n;});
        eq.words.clear();eq.r=Audit::r=3;
        for(int i=0;i<count;i++){
            if(eliminate(ws[i]))return;
            eq.words.push_back(ws[i]);
        }
        unknown("contact equations not refuted");
    }
    W Atemp[12];
    void combine(const Map& f,const Map& g){
        ++combines;
        int left[]={4095,4095};
        tot=0;
        for(int k=0;k<nd;k++){
            int h=f.at[k]==255;
            assert(h==(g.at[k]!=255));
            int a=h?g.at[k]:f.at[k];
            assert(a>=0&&a<12&&(left[h]>>a&1));
            left[h]^=1<<a;
            auto &v=arcs[tot++];
            v.i=B[a].i;v.j=D[k].i;
            word(v.a,B[a].a,h+2);word(v.b,D[k].a,0);
        }
        c[0].n=0;
        join();
    }
    int quotient() const{
        int u=0;
        for(int m:input){
            int v=0;
            while(m){v^=m&1;u+=v;m>>=1;}
            if(v)return 100;
        }
        return u;
    }
    void solve(){
        combines=trials=0;
        if(quotient()<10){joined=0;return;}
        table.clear();joined=0;
        for(int t=1;t<8;t++){
            for(int i=0;i<4;i++){
                avail[i]=0;
                for(int j=0;j<4;j++)if(i!=j&&!(((t>>i)^(t>>j))&1))avail[i]|=sources[j];
            }
            memset(&now,255,sizeof(now));
            stable_sort(seq,seq+nd,[&](int a,int b){return __builtin_popcount(avail[D[a].i])<__builtin_popcount(avail[D[b].i]);});
            rec(0,0,t,0,4095,State{});
        }
        for(const auto &[key,v]:table){
            int dual=key^((1<<nd)-1);
            if(key>=dual)continue;
            auto at=table.find(dual);if(at==table.end())continue;
            joined+=v.size()*at->second.size();
            for(const auto& x:v)for(const auto& y:at->second)combine(x,y);
        }
    }
};
int main() try {
    auto a=make_unique<Four>();
    int expected=0;
    while(a->read()){
        if(a->index!=expected++)throw runtime_error("profile order");
        a->solve();
        if(a->joined!=a->combines)throw runtime_error("incomplete product");
        cout<<a->index<<' '<<a->common<<' '<<a->quotient()<<' '
            <<a->nodes<<' '<<a->maps<<' '<<a->joined<<' '
            <<a->combines<<' '<<a->trials<<'\n';
    }
    if(!cin.eof()||expected!=2776)throw runtime_error("incomplete input");
    if(!cout.flush())throw runtime_error("incomplete log");
}
catch(const std::exception& e){
    cerr<<"verification failed: "<<e.what()<<'\n';
    return 1;
}
