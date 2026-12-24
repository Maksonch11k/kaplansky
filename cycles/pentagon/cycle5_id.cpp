#include "cycle5_id.hpp"
#include <cassert>
#include <cstdio>
int main(){
    int data[20]={0,1,0,1, 1,2,0,1, 2,3,0,1, 3,4,0,2, 0,4,2,0};
    int k=0;
    for(int i=0;i<59049;i++){
        int a=i;
        for(int j=9;j>=0;--j){
            data[4*(j/2)+2+(j%2)]=a%3;
            a/=3;
        }
        int id=forbiddenCycle5(3,28,5,5,data);
        if(!id)continue;
        ++k;
        int bound=(id==12)?36:40;
        assert(forbiddenCycle5(3,bound,5,5,data)==id);
        assert(!forbiddenCycle5(3,bound+2,5,5,data));
        assert(!forbiddenCycle5(4,28,5,5,data));
        assert(!forbiddenCycle5(3,28,6,5,data));
        assert(!forbiddenCycle5(3,28,5,4,data));
        for(int j=0;j<20;j++){
            ++data[j];
            assert(!forbiddenCycle5(3,28,5,5,data));
            --data[j];
        }
        std::printf("%d ",id);
        for(int j=0;j<10;j++)std::printf("%d",data[4*(j/2)+2+(j%2)]);
        std::printf(" %d\n",bound);
    }
    assert(k==3);
}
