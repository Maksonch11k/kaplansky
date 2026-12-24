#include <iostream>
#include "kap_engine.hpp"
// Input consists of unmodified stars emitted by the v6.2.1 catalogue.
int main(){
    kap::Engine e;
    int n,m,i,d;
    while(std::cin>>n>>m>>i>>d){
        if(!((n==6&&m==12)||(n==7&&m==10))||n!=d)return 2;
        int32_t star[28];
        for(int j=0;j<4*d;++j)if(!(std::cin>>star[j]))return 2;
        int c=e.classify(n,4,star,n);
        if(c!=0&&c!=3)continue;
        kap::Engine::Basis b;
        e.saveBasis(b,true);
        if(b.r!=2||b.words.size()!=size_t(n+4))continue;
        int marks=0;
        for(int j=0;j<n;++j){
            auto w=b.words[j];
            if(!w.n)marks|=1;
            if(w.n==1&&w[0]>0&&w[0]<=2)marks|=1<<w[0];
        }
        if(marks==7)std::cout<<n<<" "<<i<<"\n";
    }
}
