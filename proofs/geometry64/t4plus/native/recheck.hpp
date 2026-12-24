#pragma once
#include "kap_engine.hpp"
#include <vector>
#include <algorithm>
#include <cstdint>
namespace kap {
// Changing the origins and the spanning forest does not change the
// equations. Keep the inverse label maps to bring back all cell products.
class Recheck {
    std::vector<int32_t> data;
    std::vector<Word> words;
    int rows,cols,base,first,mode;
    int row(int a)const{return (base+(mode&1?rows-a:a))%rows;}
    int column(int i)const{return (first+i)%cols;}
public:
    const int32_t* prepare(const int32_t* old,int depth,int n,int k,int trial){
        rows=n;cols=k;mode=trial;
        base=(trial*3+1+trial/3)%n;
        first=(trial*5+1+trial/2)%k;
        data.resize(4*depth);
        // Reversing the edges also changes the tie-break among relators.
        for(int i=0;i<depth;i++){
            int t=(trial&2)?depth-1-i:i;
            auto in=old+4*t;
            auto out=data.data()+4*i;
            out[0]=column(in[0]);out[1]=column(in[1]);
            out[2]=row(in[2]);out[3]=row(in[3]);
        }
        return data.data();
    }
    const Word* restore(const Engine& e){
        words.resize(rows+cols);
        for(int i=0;i<rows;i++)words[i]=e.rows()[row(i)];
        for(int i=0;i<cols;i++)words[i+rows]=e.columns()[column(i)];
        return words.data();
    }
};
}
