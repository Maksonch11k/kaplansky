#pragma once
#include "kap_engine.hpp"
namespace kap {
struct S4Gap64 {
    // Both rows and relations must use the SAME dense names.
    static int initial(Word& w,int t){
        int n=0;
        while(w.n&&std::abs(w[0])==t){
            n+=w[0]==t?1:-1;
            ++w.p;--w.n;
        }
        return n;
    }
    static bool shape(const Word* a,int t,int x){
        int lo=0,hi=0,k=0,p=0,z=0;
        bool seen=false;int heights[4],used=0;
        for(int i=0;i<6;i++){
            Word w=a[i];int h=initial(w,t);
            if(!w.n){
                if(used==4||std::find(heights,heights+used,h)!=heights+used)return false;
                heights[used++]=h;
                if(!seen)lo=hi=h;
                lo=std::min(lo,h);hi=std::max(hi,h);seen=true;
                continue;
            }
            if(w[0]!=x||k>=2)return false;
            ++w.p;--w.n;
            int r=initial(w,t);
            if(w.n)return false;
            if(k&&(p!=h||std::abs(z-r)!=3))return false;
            p=h;z=r;++k;
        }
        return k==2&&hi-lo==3;
    }
    static bool gap(const Word* b,int count,int t){
        for(int i=0;i<count;i++){
            Word u=b[i];int h=initial(u,t);
            for(int j=0;j<i;j++){
                Word v=b[j];int k=initial(v,t);
                if(std::abs(h-k)>=3&&u.n==v.n&&
                    (!u.n||!std::memcmp(u.p,v.p,u.n*sizeof(*u.p))))return true;
            }
        }
        return false;
    }
    static bool reject(const Engine::Basis& a,int n,int m){
        if(n!=6||m!=12||a.r!=2||a.n!=6||a.k<2||a.k>m||a.words.size()<=size_t(n+a.k))return false;
        for(int j=n+a.k;j<int(a.words.size());++j){
            Word w=a.words[j];if(w.n!=14)continue;
            for(int i=0;i<7;i++){
                int x=w[i],u=w[i+1],t=std::abs(u);
                if(!x||!t||std::abs(x)==t||w[i+7]!=-x)continue;
                int k=1;
                while(k<=6&&w[i+k]==u&&w[(i+k+7)%14]==-u)++k;
                if(k==7&&(shape(a.words.data(),t,x)||shape(a.words.data(),t,-x))&&
                   gap(a.words.data()+6,a.k,t))return true;
            }
        }
        return false;
    }
};
}
