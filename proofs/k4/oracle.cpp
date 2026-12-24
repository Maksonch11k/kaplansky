#include <algorithm>
#include <cassert>
#include <iostream>
#include <vector>
#include <random>
#include <tuple>
#include <cstdint>
using U=uint64_t;
struct Word:std::vector<int>{using std::vector<int>::vector;};
#include "shear.hpp"
#include "shift_witness.hpp"

static void push(Word& v,int x){
    if(!v.empty()&&v.back()==-x)v.pop_back();
    else v.push_back(x);
}
static Word inverse(Word a){
    std::reverse(a.begin(),a.end());for(int& x:a)x=-x;return a;
}
static U explicit_shift(const Word& a,int d,int u,int v){
    // Work in the free group first. No tuple arithmetic in this oracle.
    Word z;
    for(int x:a){
        if(abs(x)==1){push(z,x*v);continue;}
        Word b;
        for(int i=0;i<abs(d);i++)b.push_back((d>0?-1:1)*v);
        b.push_back(2*u);
        if(x<0)b=inverse(b);
        for(int t:b)push(z,t);
    }
    while(z.size()>=2&&z.back()==-z.front()){z.pop_back();z.erase(z.begin());}
    U best=~U(0);
    for(const Word& w:{z,inverse(z)})for(size_t i=0;i<w.size();i++)if(abs(w[i])==2){
        U val=1;
        for(size_t j=0;j<w.size();){
            int s=w[(i+j++)%w.size()],e=0;
            assert(abs(s)==2);
            while(j<w.size()&&abs(w[(i+j)%w.size()])==1)e+=w[(i+j++)%w.size()];
            if(abs(e)>31)return 0;
            val=val*128+(s<0?64:0)+e+31;
        }
        best=std::min(best,val);
    }
    return best;
}
int main(){
    std::mt19937 rng(17023);
    int trials=0;
    for(int repeat=0;repeat<25000;++repeat){
        Word w;
        int n=2+rng()%28;
        for(int j=0;j<n;j++){
            int t=(1+int(rng()%2))*(rng()%2?1:-1);
            push(w,t);
        }
        while(w.size()>=2&&w.back()==-w.front()){w.pop_back();w.erase(w.begin());}
        Shear::Cycle c;
        if(!c.load(w))continue;
        int d=int(rng()%27)-13;
        for(int u:{1,-1})for(int v:{1,-1}){
            assert(c.code(d,u,v)==explicit_shift(w,d,u,v));trials++;
        }
    }
    // Known reverse contacts in the central extension (xt^s)^2=t^h.
    int tests=0;
    for(int h=3;h<=17;h++)for(int s=-8;s<=8;s++)for(int k=-3;k<=3;k++){
        chain_witness::State z{};
        assert(z.square(s,h-s));
        assert(z.conjugate(h,h));
        assert(z.square(s+k*h,h-s+k*h));
        assert(!z.proves_ea()&&!z.changes_scale());
        assert(!z.square(s+k*h,h-s+k*h+1));
        tests++;
    }
    std::cout<<"checked "<<trials<<" shifts, "<<tests<<" reverse families\n";
}
