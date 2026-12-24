#include "nogoods.hpp"
#include <fstream>
#include <iostream>
#include <cassert>
using namespace kap;
int main(){
    std::ifstream in("transfer/v4.bin",std::ios::binary);
    std::vector<uint8_t> v{std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
    PairArchive index(v.data(),v.size());
    assert(index.size()==383271);
    RuleBank proof;
    int fixed=0,portable=0;
    for(int j=0;j<index.size();j++){
        PairRule p;
        assert(index.record(j,p));
        int code=proof.prove(p);
        if(p.allRows){assert(code==2||code==1);++fixed;}
        else{assert(code==1);++portable;}
    }
    assert(portable==349129&&fixed==34142);
    // Forge a wildcard rule whose proof requires exactly three rows.
    const uint8_t fake[]={'K','N','G','1',1,0,0,0,2,0,17,16,33,0,0,0};
    PairArchive bad(fake,sizeof fake);
    PairRule p;
    assert(bad.record(0,p)&&!p.allRows);
    proof.attach(&bad);
    assert(!proof.historic(p,4));
    assert(!proof.match(p,4));
    proof.attach(&index);
    const int32_t edges[]={0,1,0,1,0,1,1,0};
    assert(p.select(edges,3)&&proof.historic(p,18));
    assert(proof.match(p,9));
    std::cout<<"Archive replay: "<<portable<<" portable / "<<fixed<<" scoped, forged wildcard rejected\n";
}
