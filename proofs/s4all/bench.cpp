#include "p12564.hpp"
#include "s4all64.hpp"
#include <iostream>
#include <sstream>
#include <ctime>
#include <map>
using namespace kap;
using namespace std;
struct Data{
 int n,m,k,r,f;
 vector<vector<int32_t>> words;
 vector<Word> v;
};
int main(int argc,char**argv){
 vector<Data> all;
 for(string line;getline(cin,line);){
    all.emplace_back();
    auto& t=all.back();int a,b;
    istringstream is(line);
    is>>t.f>>a>>b>>t.n>>t.m>>t.k>>t.r;
    for(string x;is>>x;){
        t.words.emplace_back();
        for(char c:x)if(c!='.')t.words.back().push_back(c>='a'?c-'a'+1:-(c-'A'+1));
    }
    for(auto& x:t.words)t.v.push_back({x.data(),int(x.size())});
 }
 map<tuple<int,int,int,int>,int>d;int times=argc>1?atoi(argv[1]):1,hits=0;
 auto start=clock();
 for(int i=0;i<times;i++)for(auto& x:all){
     int c=S4All64::hit(x.v.data(),x.n,x.v.data()+x.n,x.k,x.m)?1:(P12564::hit(x.v.data(),x.n,x.m)?2:-1);
     hits+=c>=0;
     if(!i){cout<<c<<'\n';++d[{x.n,x.r,int(x.words.size())-x.n-x.k,c}];}
 }
 cerr<<hits<<" total "<<double(clock()-start)*1e9/CLOCKS_PER_SEC/times/all.size()<<" ns\n";
 for(auto& [key,v]:d){auto [n,r,t,c]=key;if(c>=0)cerr<<n<<" "<<r<<" "<<t<<" "<<c<<" "<<v<<'\n';}
}
