#pragma once
#include "residue64.hpp"
#include "adjust64.hpp"
namespace kap {
struct JointProof64{
 Engine alt;
 Engine::Basis b;
 Charts charts;
 EquationCache e2;
 TrialTable<2,7680> t2;
 bool prove(const Engine::Basis& a,Word w,bool square=false){
    int count=int(a.words.size());
    const bool quick=square&&count==1;
    if(count>=a.r-1&&count<=7&&w.n<=64){
      bool ok=true;
      for(auto v:a.words)if(v.n>64)ok=false;
      if(ok){
        Word words[8];std::copy_n(a.words.begin(),count,words);words[count]=w;
        bool bad=t2.solve<true,true,true>(words,count+1,quick?1024:7680,true);
        if(bad)return true;
      }
    }
    // A missed proof keeps this branch alive for the DFS.
    if(quick)return false;
    int g=alt.impose(a,w);
    if(g==3)g=alt.certificate(true);
    return g>0;
 }
};
}
