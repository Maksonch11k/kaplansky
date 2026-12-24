#include "before.hpp"
#define kap fast
#include "../../native/tail_cosets.hpp"
#undef kap
#include <cassert>
#include <random>
#include <iostream>
#include <array>
struct Word {const int* p; int n; int operator[](int i)const{return p[i];}};
std::mt19937 rng(173977);
template<int Rank>
void compare(){
    kap::TrialTable<Rank,768> a{};
    fast::TrialTable<Rank,768> b{};
    int yes=0;
    for(int t=0;t<50000;++t){
        Word words[8];int data[8][64];int nr=1+rng()%8;
        for(int i=0;i<nr;++i){
            int n=2+rng()%(t%7?14:63);
            for(int j=0;j<n;++j){
                int x;
                do{x=(1+int(rng()%Rank))*(rng()%2?1:-1);}while(j&&(x==-data[i][j-1]||(j+1==n&&x==-data[i][0])));
                data[i][j]=x;
            }
            words[i]={data[i],n};
        }
        int limit=1+rng()%768;
        a.n=b.n=0;
        auto trial=[&](auto &table){
            switch(t%4){
                case 0:return table.template solve<true,true,true>(words,nr,limit,true);
                case 1:return table.template solve<false>(words,nr,limit,true);
                case 2:return table.template solve<true,true>(words,nr,limit,true);
                default:return table.template solve<false>(words,nr,limit,false);
            }
        };
        bool ans=trial(a);yes+=ans;
        assert(ans==trial(b));
        assert(a.n==b.n);
        for(int i=1;i<=a.n;++i){
            assert(a.F[i]==b.F[i]);
            for(int s=0;s<2*Rank;++s)assert(a.T[i][s]==b.T[i][s]);
        }
    }
    std::cout<<"rank="<<Rank<<" cases=50000 affirmative="<<yes<<" identical transitions and parents\n";
}
int main(){compare<2>();compare<3>();}
