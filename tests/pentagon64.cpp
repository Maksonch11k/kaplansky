#include "map_state.hpp"
#include <iostream>
#include <cassert>
#include <algorithm>
#include <vector>
// Generate the full D5 x S3 orbit independently of the lookup procedure.
int main(){
    using namespace kap;
    std::vector<int> expected(59049);
    int visits=0;
    for(auto raw:{"0101010220","0101201021","0101210120"}){
        int bound=raw[4]=='2'&&raw[5]=='0'?36:40;
        int perm[]={0,1,2};
        do{
            int x[5],y[5];
            for(int i=0;i<5;i++){
                x[i]=perm[raw[2*i]-'0'];y[i]=perm[raw[2*i+1]-'0'];
            }
            std::swap(x[4],y[4]);
            for(int m:{36,38,40,42})for(int omit=0;omit<5;omit++){
                MapState s(3,m);
                for(int i=0;i<5;i++)if(i!=omit)s.add(i,(i+1)%5,x[i],y[i]);
                for(int r:{1,-1}){
                    int j=omit,k=(omit+1)%5,a=x[omit],b=y[omit];
                    if(r<0){std::swap(j,k);std::swap(a,b);}
                    int key=0;
                    for(int t=0;t<5;t++){
                        int i=(omit+5+t*r)%5;
                        key=key*9+(r>0?3*x[i]+y[i]:3*y[i]+x[i]);
                    }
                    expected[key]=std::max(expected[key],bound);
                    assert(s.closesPentagon(j,k,a,b)==(m<=bound));
                    s.add(j,k,a,b);
                    assert(s.closesPentagon(j,k,a,b)==(m<=bound));
                    s.remove(j,k,a,b);
                    ++visits;
                }
            }
        }while(std::next_permutation(perm,perm+3));
    }
    int hits=0;
    for(int key=0;key<59049;key++){
        int w[10],t=key;
        for(int i=9;i>=0;i--){w[i]=t%3;t/=3;}
        assert(MapState::pentagonLimit(w)==expected[key]);
        hits+=expected[key]>0;
    }
    std::cout<<"59049 words, "<<hits<<" hits, "<<visits<<" edges tested before and after add\n";
}
