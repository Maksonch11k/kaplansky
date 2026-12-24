#include "differences.hpp"
#include <array>
#include <cassert>
#include <iostream>
#include <map>
#include <numeric>
#include <random>
#include <vector>

// Construct realizable partial pairings independently from the solver.
// The last two test groups are noncommutative and torsion-free.
using Point=std::array<int,3>;
using Edge=std::array<int32_t,4>;
using Input=std::vector<int32_t>;
static Point product(Point a,Point b,int mode){
    if(mode==0)return {a[0]+b[0],0,0};
    if(mode==1)return {a[0]+b[0],a[1]+b[1],a[2]+b[2]+a[0]*b[1]};
    return {a[0]+(a[1]%2?-b[0]:b[0]),a[1]+b[1],0};
}
static std::mt19937 rnd(413171);
static int checks=0,extra=0,rewinds=0;
static std::vector<Point> support(int n,int mode){
    std::vector<Point> points;
    for(int i=0;i<n;++i){
        if(!mode)points.push_back({i-4,0,0});
        else if(mode==1)points.push_back({i%2-1,i/2%2-1,i/4-1});
        else points.push_back({i%3-1,i/3-2,0});
    }
    std::shuffle(points.begin(),points.end(),rnd);
    return points;
}
static void valid(int n,int m,int mode){
    auto A=support(n,mode),B=support(m,mode);
    std::vector<Point> values;
    std::map<Point,std::vector<int>> groups;
    for(auto b:B)for(auto a:A){
        auto v=product(a,b,mode);
        groups[v].push_back(int(values.size()));values.push_back(v);
    }
    std::vector<Edge> pairs;
    for(auto& kv:groups){
        auto& cells=kv.second;
        std::shuffle(cells.begin(),cells.end(),rnd);
        for(size_t j=1;j<cells.size();j+=2){
            int x=cells[j-1],y=cells[j];
            pairs.push_back({x/n,y/n,x%n,y%n});
        }
    }
    std::shuffle(pairs.begin(),pairs.end(),rnd);
    kap::Differences test;
    int kept=0;
    for(int step=0;step<4;++step){
        Input input;
        for(auto e:pairs)input.insert(input.end(),e.begin(),e.end());
        int depth=int(pairs.size());
        for(int d=kept+1;d<=depth;++d){
            assert(!test.check(n,m,m,input.data(),d));
            ++checks;
            if(auto eq=test.overlay(m,d)){
                for(int i=0;i<n*m;++i)if(eq[i]>=0){
                    assert(eq[i]<i&&values[i]==values[eq[i]]);
                    ++extra;
                }
            }
        }
        kept=rnd()%(depth+1);
        test.rewind(kept);
        ++rewinds;
        // An arbitrary extension need not be consistent. Its result,
        // including the first bad depth, must agree with a clean replay.
        if(kept<n*m/2){
            input.resize(kept*4);
            input.insert(input.end(),{0,1,int(rnd()%n),int(rnd()%n)});
            kap::Differences fresh;
            int x=fresh.check(n,m,m,input.data(),kept+1);
            assert(x==test.check(n,m,m,input.data(),kept+1));
            test.rewind(kept);
        }
        std::shuffle(pairs.begin()+kept,pairs.end(),rnd);
    }
}
int main(){
    for(int i=0;i<600;++i){
        int n=3+rnd()%7,m=n+rnd()%5;
        for(int k=0;k<3;++k)valid(n,m,k);
    }
    // A nontrivial element of order two would be required.
    for(int n:{3,8,30,64}){
        kap::Differences d;
        int m=n+2-(n%2);if(n==64)m=n;
        Input bad={0,1,0,1, 0,1,1,0};
        assert(!d.check(n,m,2,bad.data(),1));
        assert(d.check(n,m,2,bad.data(),2)==2);
        d.rewind(1);
        bad[5]=m-1;
        assert(!d.check(n,m,m,bad.data(),2));
        d.rewind(0);bad[5]=1;
        assert(d.check(n,m,2,bad.data(),2)==2);
    }
    // Exercise growth to the maximum supported width and rewind.
    kap::Differences wide;
    Input data={0,1,0,1, 1,16,2,3, 16,511,4,5};
    for(int i:{1,2,3})assert(!wide.check(8,512,data[4*i-3]+1,data.data(),i));
    wide.rewind(1);
    assert(!wide.check(8,512,512,data.data(),3));
    assert(checks>10000&&extra>1000);
    std::cout<<"realizable prefixes "<<checks<<", verified links "<<extra
             <<", rollbacks "<<rewinds<<", torsion and growth OK\n";
}
