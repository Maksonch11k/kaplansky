#include "shifts.hpp"
#include <cassert>
#include <iostream>
using W=std::vector<int32_t>;
int main(){
    // A = {1,x,y,x^d y}. Change which row survives the elimination.
    // The order of 1+t^d at t=1 is even exactly for d even.
    int tests=0;
    for(int d=2;d<=62;d++)for(int x=1;x<=3;x++)for(int y=1;y<=3;y++)if(x!=y){
        int z=6-x-y;
        W rel{z,-y};
        for(int i=0;i<d;i++)rel.push_back(-x);
        W raw;
        for(auto it=rel.rbegin();it!=rel.rend();it++){
            raw.push_back(std::max(*it,0));raw.push_back(std::max(-*it,0));
        }
        kap::Word cycle{raw.data(),int(raw.size())};
        kap::Engine e;
        assert(e.classifyBouquet(4,&cycle,1)==0);
        assert(e.rank==2);
        // Only use the row test. One column does not constrain the number
        // of cosets, and the synthetic bouquet columns are not consulted.
        assert(kap::ShiftTest::left(4,17,1,e)==(d%2==0));
        assert(kap::ShiftTest::left(4,7,1,e));
        assert(!kap::ShiftTest::left(4,18,1,e));
        tests+=3;
    }
    std::cout<<tests<<" left shifts in different alphabets verified\n";
}
