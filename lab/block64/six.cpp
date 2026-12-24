// Compile against the experimental copy with six.patch applied.
#include "map_state.hpp"
#include <cassert>
#include <numeric>
#include <random>
#include <cstdio>
#include <algorithm>
#include <vector>
#include <array>
int main(){
    std::mt19937 gen(610612);
    int hits=0,matches=0;
    for(int width:{6,7,9,12})for(int r=0;r<1000;r++){
        kap::MapState s(6,12);
        int a[12][12]={},d[12]={};
        std::vector<std::array<int,4>> undo;
        std::vector<int> cells(width*6);
        std::iota(cells.begin(),cells.end(),0);
        std::shuffle(cells.begin(),cells.end(),gen);
        auto check=[&](int i,int j){
            bool expected=false;
            if(d[i]>=4&&d[j]>=4){
                unsigned mask=0;
                for(int l=0;l<width;l++)if(d[l]>=4)mask|=1u<<l;
                auto edges=[&](unsigned b){
                    int total=0;
                    for(int x=0;x<width;x++)if(b>>x&1)
                        for(int y=0;y<x;y++)if(b>>y&1)total+=a[x][y];
                    return total;
                };
                for(unsigned sub=mask;sub;sub=(sub-1)&mask){
                    if(__builtin_popcount(sub)!=6||!(sub>>i&1)||!(sub>>j&1))continue;
                    int total=edges(sub);
                    if(total>16)expected=true;
                    if(total==16)for(unsigned b=sub;b;b=(b-1)&sub)
                        if(__builtin_popcount(b)==4&&edges(b)>7)expected=true;
                }
            }
            assert(expected==s.manyInSix(i,j,width));
            assert(expected==s.manyInSix(j,i,width));
            hits+=expected;matches++;
        };
        for(unsigned l=1;l<cells.size();l+=2){
            int i=cells[l]/6,j=cells[l-1]/6,p=cells[l]%6,q=cells[l-1]%6;
            if(i==j||p==q)continue;
            ++a[i][j];++a[j][i];++d[i];++d[j];
            s.add(i,j,p,q);undo.push_back({i,j,p,q});check(i,j);
        }
        while(!undo.empty()){
            auto [i,j,p,q]=undo.back();undo.pop_back();
            s.remove(i,j,p,q);
            --a[i][j];--a[j][i];--d[i];--d[j];check(i,j);
        }
    }
    assert(hits>0);
    printf("%d checks, %d hits\n",matches,hits);
}
