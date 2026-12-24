#include "residue64.hpp"
#include <iostream>
#include <cassert>
#include <random>
#include <set>
using namespace kap;
using V=std::vector<int32_t>;
static int value(Word w){int h=0;for(int a:w)h+=a;return h;}
int main(){
 for(int j=0;j<128;j++){auto v=Residue64::bit(j);assert(Residue64::low(v)==j&&Residue64::pop(v)==1);}
 // Charts concerns noncommuting generators. For this independent
 // additive oracle disable it, leaving the equation caches intact.
 struct Dummy {bool reject(const Engine::Basis&,Word,Charts::Prefix*)const{return false;}} chart;
 long long shared=0,wait=0,flush=0,hits=0,deep=0,saturated=0;
 std::mt19937 rnd(61133);int total=0,mixed=0,probes=0,maxindex=0;
 for(int n:{5,8})for(int m:(n==5?std::vector<int>{14}:std::vector<int>{8,16}))for(int q=0;q<72;++q){
  constexpr int t=2;
  // Letters 1 and 2 have weights 1 and 2. Rows have weights 0..n-1.
  std::vector<V> words={{},{1},{2},{2,1},{2,2},{2,2,1},{2,2,2},{2,2,2,1}};
  words.resize(n);
  std::set<int> unknown{8,q&1?9:16};
  // Independently enumerate old products of the required additive
  // weight for each future position. Remove one future-future pair.
  std::vector<std::pair<int,int>> old;
  std::set<int> fixed{6,7,q&1?11:9,10,15,17};
  for(int z=1;fixed.size()<size_t(m-t);++z)if(!unknown.count(z))fixed.insert(z);
  bool fail=false;
  for(int z:unknown)for(int j=0;j<n;++j){
    if((q&1)&&((z==8&&j==1)||(z==9&&j==0)))continue;
    std::vector<int> possible;
    for(int p=0;p<n;++p)if(p!=j&&fixed.count(z+j-p)&&
      std::find(old.begin(),old.end(),std::make_pair(z+j-p,p))==old.end())possible.push_back(p);
    if(possible.empty()){fail=true;break;}
    int p=possible[rnd()%possible.size()];int u=z+j-p;
    fixed.insert(u);old.emplace_back(u,p);
  }
  if(fail)continue;
  const int k=fixed.size();assert(k+t==m);
  for(int x:fixed){
    V word(x/2,2);if(x%2)word.push_back(x%2);
    words.push_back(word);
  }
  MapState state(n,m);std::fill(state.target.begin(),state.target.end(),0);
  for(auto [z,p]:old){
    int i=std::distance(fixed.begin(),fixed.find(z));
    state.target[i*n+p]=-1;
  }
  Engine::Basis b;b.r=2;b.n=n;b.k=k;
  // Include nonempty hereditary presentations, a duplicate, and an
  // overfull key. All prescribed relators vanish in the additive model.
  if((q%8)==0||(q%8)==2){
    int count=(q%8)==0?7:3;
    for(int h=1;h<=count;h++){
      V w(h,1);w.push_back(2);w.insert(w.end(),h,-1);w.push_back(-2);
      words.push_back(w);
    }
    words.push_back({2,1,-2,-1});
  }
  for(auto& u:words)b.words.push_back({u.data(),int(u.size())});
  {
    auto s=std::make_unique<Residue64>();
    auto prove=[&](const Engine::Basis& a,Word w,const EquationCache::Key* saved){
      ++probes;
      if(a.words.size()>2)++deep;
      if(a.words.size()>5)++saturated;
      EquationCache::Key exact{};
      bool complete=true;
      for(auto rel:a.words){
          assert(value(rel)==0);
          complete=complete&&EquationCache::extend(exact,rel,a.r);
      }
      complete=complete&&EquationCache::extend(exact,w,a.r);
      assert(complete==(saved!=nullptr));
      if(saved){
          assert(exact.a==saved->a&&exact.b==saved->b&&exact.c==saved->c);
          assert(exact.d==saved->d&&exact.e==saved->e&&exact.f==saved->f);
      }
      return value(w)!=0;
    };
    auto before=s->open;
    EquationCache mem;
    assert(!s->reject(b,n,m,k,state,chart,mem,3000000,prove));
    assert(s->open>before&&s->budget>0);
    shared+=s->shared;wait+=s->wait;flush+=s->flush;hits+=s->hitMemo;
    if(!total){
      auto guard=std::make_unique<Residue64>();
      assert(!guard->reject(b,n,m,k,state,chart,mem,0,prove)&&guard->budget<0);
    }
    ++total;mixed+=q&1;maxindex=std::max(maxindex,n*m-1);
  }
 }
 std::cerr<<total<<" "<<mixed<<" "<<shared<<" "<<wait<<" "<<flush<<" "<<hits<<" "<<deep<<" "<<saturated<<" "<<maxindex<<std::endl;assert(total>50&&mixed>20&&shared&&wait&&flush&&hits&&deep&&saturated&&maxindex==127);
 std::cout<<"checks "<<total<<" mixed "<<mixed<<" probes "<<probes<<" max "<<maxindex<<" shared "<<shared<<" pending "<<wait<<" flush "<<flush<<" memo "<<hits<<" depth3 "<<deep<<" depth6 "<<saturated<<std::endl;
}
