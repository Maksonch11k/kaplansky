#pragma once
#include "kap_engine.hpp"
namespace kap {
struct Meet7 {
    static int initial(Word& w,int t){
        int n=0;
        while(w.n&&std::abs(w[0])==std::abs(t)){
            n+=w[0]==t?1:-1;
            ++w.p;--w.n;
        }
        return n;
    }
    // R is a cyclic permutation of t^-1 z^-1 t^2 z t z^-1 t^-2 z
    // or of its inverse. Any x=t^p z gives the same relation.
    static bool relation(Word w,int t,int z){
        if(w.n!=10)return false;
        int a[]={-t,-z,t,t,z,t,-z,-t,-t,z};
        for(int i=0;i<10;i++){
            int j=0;
            while(j<10&&w[(i+j)%10]==a[j])++j;
            if(j==10)return true;
            j=0;
            while(j<10&&w[(i+j)%10]==-a[9-j])++j;
            if(j==10)return true;
        }
        return false;
    }
    static bool shape(const Word* a,int k,int t,int z){
        // The three rows in <t> and four t^p z t^q rows.
        int p[4],q[4],l=0;
        unsigned seen=0;
        for(int i=0;i<7;i++){
            Word w=a[i];int h=initial(w,t);
            if(!w.n){
                if(h==0)seen|=1;
                else if(h==-1)seen|=2;
                else if(h==-3)seen|=4;
                else return false;
            }else{
                if(w[0]!=z||l==4)return false;
                ++w.p;--w.n;p[l]=h;q[l++]=initial(w,t);
                if(w.n)return false;
            }
        }
        if(seen!=7||l!=4)return false;
        int h=*std::min_element(p,p+4);
        for(int j=0;j<4;j++){
            if(p[j]==h){
                if(q[j]==0)seen|=8;
                if(q[j]==1)seen|=16;
                if(q[j]==-2)seen|=32;
            }
            if(p[j]==h+2&&q[j]==0)seen|=64;
        }
        if(seen!=127)return false;
        unsigned col=0;
        for(int i=7;i<7+k;i++){
            Word w=a[i];int b=initial(w,t);
            if(!w.n){
                if(b==0)col|=1;
                if(b==1)col|=2;
                if(b==2)col|=4;
                if(b==-3)col|=8;
            }else if(w.n>=4&&w[0]==-z&&w[1]==t&&w[2]==t&&w[3]==z){
                w.p+=4;w.n-=4;
                if(initial(w,t)+b==1&&!w.n)col|=16;
            }
        }
        return col==31;
    }
    static bool reject(const Engine::Basis& a,int n,int m){
        if(n!=7||m!=10||a.r!=2||a.n!=7||a.k<5)return false;
        for(int j=n+a.k;j<int(a.words.size());++j){
            auto w=a.words[j];if(w.n!=10)continue;
            for(int t:{1,2,-1,-2}){
                int u=3-std::abs(t);
                for(int z:{u,-u})if(relation(w,t,z)&&shape(a.words.data(),a.k,t,z))return true;
            }
        }
        return false;
    }
};
}
