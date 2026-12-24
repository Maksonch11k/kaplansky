#include "lemmas.hpp"
#include <cassert>
#include <random>
#include <iostream>
using namespace kap;
int main(){
    std::mt19937 rng(82564);
    Lemmas b;
    int32_t x[]={1,1,2,-1,2}, y[]={1,2,1,-2}, z[]={3,1,2}, w[]={-2,1,-2,-1,-1};
    assert(b.add(2,{{x,5},{y,4}},7));
    assert(b.add(3,{{z,3},{x,5}},8));
    Word words[]={{x,5},{y,4},{z,3},{w,5}};
    assert(!b.check(2,words,1,{},5));
    assert(b.check(2,words,1,words[1],5));
    assert(!b.check(3,words,2,{},4));
    assert(b.check(3,words,3,{},4));
    assert(b.check(2,words+1,1,words[3],2));
    int count=0;
    b.flush([&](int32_t* buf,int n){
        assert(n==6&&buf[0]==7&&buf[1]==2&&buf[2]==7&&buf[3]==8&&buf[4]==1&&buf[5]==4);
        ++count;
    });
    assert(count==1);
    b.flush([](int32_t*,int){assert(false);});
    for(int i=0;i<20000;i++){
        int r=2+(rng()&1);
        Word a[6];int n=1+rng()%6;
        EquationCache::Key k;
        for(int j=0;j<n;j++){
            int t=rng()%4;
            if(t==2&&r==2)t=3;
            a[j]=words[t];
            assert(EquationCache::extend(k,a[j],r));
        }
        assert(b.ready(r,k,2)==b.check(r,a,n,{},2));
    }
    // Compare the prefix accelerator with exhaustive subset lookup,
    // including collisions between rank 2 and rank 3 and repeated words.
    Lemmas ref,opt;
    for(int i=0;i<4096;i++){
        int r=2+(rng()&1);
        uint64_t x=1+rng()%512,y=1+rng()%512,z=1+rng()%512;
        if(x<y)std::swap(x,y);
        if(y<z)std::swap(y,z);
        if(x<y)std::swap(x,y);
        EquationCache::Key k{x,i%107?y:0,i%5&&i%107?z:0};
        opt.install(r,k,i);ref.install(r,k,i);
    }
    for(int i=0;i<100000;i++){
        int r=2+(rng()&1),n=1+rng()%9;
        uint64_t w[9];
        for(int j=0;j<n;j++)w[j]=1+rng()%512;
        std::sort(w,w+n,std::greater<uint64_t>());
        auto brute=[&](){
            for(int a=0;a<n;a++){
                if(ref.has({w[a]},r,n))return true;
                for(int j=a+1;j<n;j++){
                    if(ref.has({w[a],w[j]},r,n))return true;
                    for(int t=j+1;t<n;t++)if(ref.has({w[a],w[j],w[t]},r,n))return true;
                }
            }
            return false;
        };
        assert(opt.checkSorted(r,w,n,n)==brute());
    }
    assert(opt.changed==ref.changed);
    for(auto i:ref.changed)assert(opt.entries[i].hits==ref.entries[i].hits&&opt.entries[i].cells==ref.entries[i].cells);
    std::cout<<"100000 filtered vs exhaustive subsets, identical winners and credits OK\n";
    std::cout<<"20000 packed and plain subset comparisons, rotations, ranks, credits OK\n";
}
