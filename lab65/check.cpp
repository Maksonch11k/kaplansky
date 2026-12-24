// Compile against unmodified 6.4. No 6.5 sources or tables are visible.
#include <iostream>
#include <fstream>
#include <set>
#include <vector>
#include <string>
#include <tuple>
#include <stdexcept>
#include <cassert>
#include "joint64.hpp"
using namespace kap;
using U=uint64_t;
std::vector<int32_t> decode(U code){
 std::vector<int32_t> v;
 while(code>1){
   int a=((code>>1)&1)+1;v.push_back(code&1?-a:a);
   code>>=2;
 }
 if(code!=1||v.empty()||v.size()>31)throw std::runtime_error("invalid code");
 std::reverse(v.begin(),v.end());return v;
}
Word view(const std::vector<int32_t>& v){return {v.data(),int(v.size())};}
std::string spell(const std::vector<int32_t>& a,int x,int y,bool invert){
 std::string s;
 for(int k:a){
  int w=std::abs(k)==1?x:y;
  s+=char('C'+(k<0?-w:w)*(invert?-1:1));
 }
 if(invert)std::reverse(s.begin(),s.end());
 return s;
}
bool equivalent(const std::vector<int32_t>& a,const std::string& u,int x,int y){
 if(a.size()!=u.size())return false;
 for(bool inv:{false,true}){
  auto w=spell(a,x,y,inv);
  if((w+w).find(u)!=std::string::npos)return true;
 }
 return false;
}
int main(int argc,char**argv){
 if(argc!=2)return 2;
 std::ifstream in(argv[1]);
 std::set<std::tuple<int,U,U>> yes;
 auto proof=std::make_unique<JointProof64>();
 Engine::Basis rel;rel.r=2;rel.n=rel.k=0;
 int p,n,q,m;U a,b,c,d;unsigned used=0,other=0,across=0,renamed=0,transfers=0;
 while(in>>p>>n>>a>>b>>q>>m>>c>>d){
   if(p<0||p>q||q>255||n<5||n>8||m<5||m>8)throw std::runtime_error("invalid proof provenance");
   auto u=decode(a),v=decode(b);auto z=spell(decode(c),1,2,false),w=spell(decode(d),1,2,false);
   if(yes.emplace(n,a,b).second){
      rel.words.assign(1,view(u));
      if(!proof->prove(rel,view(v),n==8))throw std::runtime_error("missing independent 6.4 proof");
   }
   bool ok=false,identical=false;
   for(int x:{1,-1,2,-2})for(int y:{1,-1,2,-2})if(std::abs(x)!=std::abs(y)){
      if((equivalent(u,z,x,y)&&equivalent(v,w,x,y))||(equivalent(v,z,x,y)&&equivalent(u,w,x,y))){
        ok=true;if(x==1&&y==2)identical=true;
      }
   }
   if(!ok)throw std::runtime_error("no simultaneous substitution");
   used++;other+=p!=q;across+=n!=m;renamed+=!identical;transfers+=!identical&&p!=q;
 }
 if(!in.eof()||!used)return 1;
 std::cout<<used<<" "<<other<<" "<<across<<" "<<renamed<<" "<<transfers<<" "<<yes.size()<<"\n";
}
