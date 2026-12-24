#include "batch.hpp"
#include "adjust.hpp"
#include <iostream>
using namespace kap;
#include "joint64.hpp"
struct Solver:JointProof64{ Engine e; };
#include <sstream>
#include <charconv>
#include <ctime>
int main(int argc,char**argv){
 int credit=0;
 if(argc!=2)return 2;
 auto end=argv[1]+std::strlen(argv[1]);
 auto res=std::from_chars(argv[1],end,credit);
 if(res.ec!=std::errc{}||res.ptr!=end||credit<1)return 2;
 int rows=0;bool all=true;
 std::string line;
 while(std::getline(std::cin,line)){
    std::istringstream input(line);
    int n,m,i,d; int32_t E[32];
    if(!(input>>n>>m>>i>>d)||i<0||!((n==5&&m==14)||(n==6&&m==12)||(n==7&&m==10)||(n==8&&m==8))||d!=n)return 2;
    bool seen[4][8]={};
    int k=1;
    for(int j=0;j<n;++j){
       auto *e=E+4*j;
       if(!(input>>e[0]>>e[1]>>e[2]>>e[3])||e[0]!=0||e[1]<1||e[1]>k||e[1]>3||e[2]!=j||
          e[3]<0||e[3]>=n||e[3]==j||seen[e[1]][e[3]])return 2;
       seen[e[1]][e[3]]=true;
       k=std::max(k,1+e[1]);
    }
    input>>std::ws;
    const bool pair=k==3&&(n==5||n==6);
    if(!input.eof()||(!pair&&k!=4))return 2;
    ++rows;
    auto t=clock();
    auto s=std::make_unique<Solver>();
    auto o=std::make_unique<Residue64>();
    o->completeSupport=true;
    int c=s->e.classify(n,k,E,d);
    bool excluded=false;
    const char* reason="classification";
    if(c==0||c==3){
       s->e.saveBasis(s->b,true);
       reason=s->b.r==2?"relations":"rank";
       int marks=0;
       if(s->b.r==2&&s->b.words.size()>=size_t(n+k)&&s->b.words.size()<=size_t(n+k)+size_t(pair)){
          reason="markers";
          for(int j=0;j<n;++j){
             auto w=s->b.words[j];
             if(!w.n)marks|=1;
             if(w.n==1&&w[0]>0&&w[0]<=2)marks|=1<<w[0];
          }
       }
       if(marks==7){
          // Reversible changes of letters followed by separate translations
          // of the supports preserve the problem, including the fixed pairs.
          adjust64::apply(s->b);
          MapState state(n,m);
          for(int j=0;j<4*d;j+=4)state.add(E[j],E[j+1],E[j+2],E[j+3]);
          excluded=o->reject(s->b,n,m,k,state,s->charts,s->e2,credit,
            [&](const Engine::Basis& a,Word w,const EquationCache::Key*){return s->prove(a,w,n==8&&m==8);});
          reason=excluded?"closed":!o->tried?"basis":o->budget<0?"budget":o->open?"open":"word_limit";
       }
    }
    all&=excluded;
    if(!o->tried)return 2;
    std::cerr<<n<<" "<<m<<" "<<i;
    for(int j=0;j<n;++j){
       std::cerr<<" _";
       for(int x:o->A[j])std::cerr<<(x==1?'a':x==-1?'A':x==2?'b':'B');
    }
    for(auto x:o->clos.table)if(x)std::cerr<<" "<<x;
    std::cerr<<"\n";
    // The external index is not authoritative. Echo all pairs so a caller
    // can check the identity of the star without trusting its number.
    std::ostringstream cells;
    for(int j=0;j<4*d;++j){if(j)cells<<',';cells<<E[j];}
    std::cout<<"{\"n\":"<<n<<",\"m\":"<<m<<",\"i\":"<<i<<",\"excluded\":"<<(excluded?"true":"false")
       <<",\"reason\":\""<<reason<<"\",\"nodes\":"<<o->nodes<<",\"probes\":"<<o->probes
       <<",\"edges\":["<<cells.str()<<"]"
       <<",\"open\":"<<o->open<<",\"cpu\":"<<double(clock()-t)/CLOCKS_PER_SEC<<"}"<<std::endl;
 }
 return rows&&!std::cin.bad()&&std::cout?int(!all):2;
}
