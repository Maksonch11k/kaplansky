#include <cubic.hpp>
#include <iostream>
#include <cassert>
#include <chrono>
int main(){
    using namespace std::chrono;
    for(int m=4;m<=20;m+=2){
        int n=0,partial=0;
        auto t=steady_clock::now();
        kap::Engine e;
        bool closed=kap::cubicExclude(m,e,n);
        std::cout<<"3x"<<m<<" closed="<<closed<<" nodes="<<n<<" ms="<<duration<double,std::milli>(steady_clock::now()-t).count()<<std::endl;
        if(!closed||!n||kap::cubicExclude(m,e,partial,n-1)||partial!=n-1)return 1;
    }
    kap::Engine e;int n;
    for(int m:{0,2,3,5,19,21,22,32,512})if(kap::cubicExclude(m,e,n)||n)return 2;
}
