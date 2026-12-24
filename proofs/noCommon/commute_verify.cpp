#include "commute.hpp"
#include <iostream>
#include <sstream>
#include <cassert>
#include <array>
using namespace kap;
using namespace std;
static Engine g;
int main(){
 int h=0;
 string line;
 while(getline(cin,line)){
    istringstream input(line);
    int f,r,k,n,out;
    input>>f>>r>>k>>n>>out;
    int L[60],raw[60];for(int i=0;i<4*n;i++)input>>L[i];
    array<int,5> p{0,1,2,3,4};
    do{
        for(int i=0;i<4*n;i++)raw[i]=i%4<2?L[i]:p[L[i]];
        int res=g.classify(5,k,raw,n);
        if(res!=3)continue;
        CommutingCosets test;
        if(!test.reject(g,5,12,k))continue;
        cout<<h<<" "<<k<<" "<<g.rank;
        for(auto v:p)cout<<" "<<v;
        auto& rel=g.R;
        for(auto w:rel){cout<<" "<<w.n;for(auto u:w)cout<<" "<<u;}
        cout<<'\n';break;
    }while(next_permutation(p.begin(),p.end()));
    ++h;
 }
}
