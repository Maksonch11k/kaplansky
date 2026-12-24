// Convert old negative matching clauses into *candidates*. No SAT proof
// or particular support size is trusted by this extractor or the loader.
// Build with g++ -O3 -std=c++17 -I native transfer/extract_v4.cpp -o extract
// Feed an old solver_v4 DIMACS inputs.cnf file on standard input.
#include "nogoods.hpp"
#include <iostream>
#include <sstream>
#include <string>
#include <set>
#include <map>
#include <cassert>
using namespace kap;
using Edge=std::array<int32_t,4>;
int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    std::vector<Edge> v(4891);
    // Reconstruct X and those signed E literals that correspond to a
    // pair of a row and a column quotient, in full_encoding.py order.
    int id=0;
    for(int u=0;u<60;u++)for(int w=u+1;w<60;w++){
        int r=u/10,c=u%10,s=w/10,d=w%10;
        if(r==s||c==d)continue;
        Edge x{c,d,r,s};
        v[++id]=x;
        int a=1+r*(11-r)/2+s-r-1;
        int i=std::min(c,d),j=std::max(c,d);
        int b=16+i*(19-i)/2+j-i-1;
        int e=1351+2*((a-1)*(120-a)/2+b-a-1)+(c>d);
        assert(e>=1351&&e<=4890&&v[e][0]==v[e][1]);
        v[e]=x;
    }
    assert(id==1350);
    RuleBank bank;
    std::map<uint64_t,std::vector<PairRule>> shapes;
    std::vector<std::vector<int>> items;
    std::string line;
    int rows=0,trials=0,proven=0,portable=0,scoped=0;
    while(std::getline(std::cin,line)){
        if(line.empty()||line[0]!='-')continue;
        std::istringstream read(line);
        int x,count=0;
        int32_t edges[4*30];
        uint64_t marks=0;
        bool end=false;
        while(read>>x){
            if(!x){end=true;break;}
            if(x>0||x< -4890||count>=30)break;
            auto e=v[-x];if(e[0]==e[1])break;
            auto used=(1ull<<(e[2]*10+e[0]))|(1ull<<(e[3]*10+e[1]));
            if(marks&used)break;
            marks|=used;
            std::copy(e.begin(),e.end(),edges+4*count++);
        }
        if(!end||count<2)continue;
        ++rows;
        for(int rev=0;rev<2;++rev){
            // (ab)^-1 = b^-1 a^-1. Replay each orientation separately.
            if(rev)for(int i=0;i<4*count;i+=4){
                std::swap(edges[i],edges[i+2]);std::swap(edges[i+1],edges[i+3]);
            }
            Nogoods test;
            int n=rev?10:6;
            ++trials;
            test.learn(bank,n,edges,count,[&](const PairRule& r){
                ++proven;
                auto& list=shapes[r.shape()];
                for(const auto& other:list){
                    if(!r.allRows&&other.allRows)continue;
                    int budget=6000;
                    if(other.embeds(r,budget))return;
                }
                list.push_back(r);
                int32_t buf[73];int size=r.pack(buf);
                if(!bank.import(buf,size,false))throw std::runtime_error("replay failed");
                if(r.allRows)++scoped;else ++portable;
                items.emplace_back(buf,buf+size);
            },true);
        }
    }
    std::sort(items.begin(),items.end(),[](auto& a,auto& b){
        return a.size()==b.size()?a<b:a.size()<b.size();
    });
    std::cerr<<rows<<" candidates, "<<trials<<" probes, "<<proven<<" recovered, "<<portable<<" portable, "<<scoped<<" scoped\n";
    std::cout<<"[";
    for(size_t i=0;i<items.size();i++){
        std::cout<<(i?",\n[":"\n[");
        for(size_t j=0;j<items[i].size();j++)std::cout<<(j?",":"")<<items[i][j];
        std::cout<<"]";
    }
    std::cout<<"\n]\n";
}
