#include "tail.hpp"
#include "shifts.hpp"
#include "polynomial.hpp"
#include <iostream>
#include <array>
#include <chrono>
#include <numeric>
#include <sstream>
using namespace std;
using namespace kap;
static Engine g;static Coverage cover{true};static Polynomial poly;static TailCosets table;
int main(){
 string row;
 int h=0;
 while(getline(cin,row)){
  istringstream input(row);int f,r,k,n,out;
  input>>f>>r>>k>>n>>out;
  int L[60],raw[60];for(int i=0;i<4*n;i++)input>>L[i];
  int best=1000000000;string saved;array<int,5> p{0,1,2,3,4};
  int tried=0;
  do{
   ++tried;
   for(int i=0;i<4*n;i++)raw[i]=i%4<2?L[i]:p[L[i]];
   int res=g.classify(5,k,raw,n);
   if(res<0)continue;
   if((res!=0&&res!=3)||(g.rank==2&&poly.check(g.rows(),5,12))||ShiftTest::reject(5,12,k,g)||ShiftTest::left(5,12,k,g)||(res==3&&g.R.size()>=2&&((g.rank==2&&cover.rejects(g.R))||g.certificate(true,&table,2560,true,true)>0))){
     best=-1;saved.clear();break;
   }
   Engine::Basis b;g.saveBasis(b,true);if(b.r<2||b.r>3)continue;
   int value=b.r*100000;
   bool good=true;
   for(auto w:b.words){value+=w.n*w.n;if(w.n>30)good=false;}
   if(!good||value>=best)continue;
   best=value;
   ostringstream os;
   os<<h<<" "<<b.r<<" "<<k<<" "<<n<<" "<<res;
   for(int i=0;i<4*n;i++)os<<" "<<raw[i];
   for(auto w:b.words){os<<" "<<w.n;for(int u:w)os<<" "<<u;}
   saved=os.str();
  }while(next_permutation(p.begin(),p.end()));
  if(best>0&&saved.empty())abort();
  if(!saved.empty())cout<<saved<<'\n';
  cerr<<h++<<" "<<r<<" "<<k<<" "<<tried<<" "<<best<<'\n';
 }
}
