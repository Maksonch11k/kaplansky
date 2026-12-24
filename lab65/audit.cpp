#include <iostream>
#include <sstream>
#include <string>
#include <fstream>
#include <cstdlib>
#include <cassert>
#include "joint64.hpp"
#include "mining65.hpp"
using namespace kap;
using Q=Mining65::Pair;
struct Origin {uint64_t a=0,b=0; int pos=-1,rows=0;};
static Origin source[1<<Mining65::bits];
int main(int argc,char** argv){
 if(argc!=2)return 2;
 std::ofstream out(argv[1]);
 Mining65 db;db.mode=2;
 int n,m,i,d,pos,nstars=0; uint64_t saved=0,used=0;
 while(std::cin>>pos>>n>>m>>i>>d){
    int32_t E[32];int k=1;
    assert(d==n&&n>=5&&n<=8&&m<=14);
    for(int j=0;j<4*d;++j){if(!(std::cin>>E[j]))return 2;if(j%4==1)k=std::max(k,1+E[j]);}
    auto proof=std::make_unique<JointProof64>();
    auto residue=std::make_unique<Residue64>();
    auto &b=proof->b;
    Engine eng;
    int c=eng.classify(n,k,E,n);assert(c==0||c==3);
    eng.saveBasis(b,true);assert(b.r==2&&b.words.size()==size_t(n+k));
    unsigned marks=0;for(int j=0;j<n;++j){auto w=b.words[j];if(!w.n)marks|=1;else if(w.n==1&&w[0]>0&&w[0]<=2)marks|=1u<<w[0];}
    assert(marks==7);++nstars;db.start(n);
    adjust64::apply(b);
    MapState state(n,m);for(int j=0;j<4*d;j+=4)state.add(E[j],E[j+1],E[j+2],E[j+3]);
    residue->completeSupport=residue->allow65=true;
    bool closed=residue->reject(b,n,m,k,state,proof->charts,proof->e2,30000000,
      [&](const Engine::Basis &a,Word w,const EquationCache::Key* key){
         bool called=false;
         auto prove=[&]{called=true;return proof->prove(a,w,n==8&&m==8);};
         bool answer=db.apply(a,w,key,prove);
         if(answer&&a.words.size()==1&&key&&key->b&&!key->c){
             auto u=a.words[0];assert(u.n>=1&&u.n<=31&&w.n>=1&&w.n<=31);
             for(auto z:{u,w})for(int x:z)assert(x==1||x==-1||x==2||x==-2);
             Q raw=Mining65::sorted(EquationCache::normal(u),EquationCache::normal(w));
             Q expected{key->a,key->b};assert(raw==expected);
             // Independent tracking of each slot. Never infer a hit from a key alone.
             Q p=db.signedKey(raw);auto j=Mining65::idx(p);auto& cur=source[j];
             assert(db.store[j].key==p);
             if(called){cur={Orbits::pack(u),Orbits::pack(w),pos,n};++saved;}
             else{
                assert(cur.pos>=0&&cur.pos<=pos);
                out<<cur.pos<<' '<<cur.rows<<' '<<cur.a<<' '<<cur.b<<' '<<pos<<' '<<n<<' '
                  <<Orbits::pack(u)<<' '<<Orbits::pack(w)<<'\n';++used;
             }
         }else assert(called);
         return answer;
      });
    assert(closed&&!residue->open&&residue->budget>=0&&used==db.stats[3]&&saved==db.stats[8]);
    std::cout<<pos<<" "<<n<<" "<<i<<" "<<residue->nodes<<" "<<residue->probes<<" "<<used<<" "<<saved<<" "<<residue->clos.filled<<" "<<residue->clos.cuts<<std::endl;
 }
 out.close();assert(out&&nstars>0);
}
