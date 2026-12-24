// Negative controls for actual Fast5 operations. Models of presentations, not zero divisors.
#include "group.hpp"
#include "compact8.hpp"
#include "torus.hpp"
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>
#include <algorithm>
#include <cstring>
using namespace std;
using namespace dense;
struct H {
    long long x=0,y=0,z=0;
    H operator*(H b)const{return {x+b.x,y+b.y,z+b.z+x*b.y};}
    H inv()const{return {-x,-y,x*y-z};}
    bool operator==(H b)const{return x==b.x&&y==b.y&&z==b.z;}
};
H value[15];
H evaluate(const Word& w){
    H a{};
    for(int i=0;i<w.n;i++){
        int g=w.w[i];a=a*(g<0?value[-g].inv():value[g]);
    }
    return a;
}
void need1(bool x,const char* why){if(!x)throw runtime_error(why);}
void validate(const State& s){
    for(int i=0;i<6;i++)need1(evaluate(s.a[i])==value[i],"row mutation");
    need1(evaluate(s.b[0])==H{},"bad normalization");
    for(int i=1;i<10;i++)need1(evaluate(s.b[i])==value[5+i],"column mutation");
    for(int i=0;i<s.nr;i++)need1(evaluate(s.r[i])==H{},"invalid relation");
}
void add(vector<int>& w,int g,int n){
    for(int i=0;i<abs(n);i++)w.push_back(n<0?-g:g);
}
int main(){
    // H = UT_3(Z). Letters 1,2 generate H, 3 is the central unit.
    value[1]={1,0,0};value[2]={0,1,0};value[3]={0,0,1};
    value[4]={1,1,0};value[5]={1,1,1};
    for(int i=6;i<15;i++)value[i]={i-6,1,2};
    mt19937 gen(741292);
    Potential tab;
    int checks=0,maxlength=0;
    for(int round=0;round<1200;round++){
        State s;s.init();
        while(s.nr<12){
            Word w;w.clear();
            int len=2+gen()%30;
            int alphabet=round%3==0?3:round%3==1?5:14;
            for(int i=0;i<len;i++)w.push((1+int(gen()%alphabet))*(gen()%2?1:-1));
            H a=evaluate(w);
            vector<int> rhs;
            // b^y a^x c^z has coordinates (x,y,z).
            add(rhs,2,a.y);add(rhs,1,a.x);add(rhs,3,a.z);
            if(w.n+rhs.size()>Word::limit)continue;
            for(auto i=rhs.rbegin();i!=rhs.rend();i++)w.push(-*i);
            if(!w.n)continue;
            w.root();
            if(!w.n)continue;
            maxlength=max(maxlength,int(w.n));s.r[s.nr++]=w;
        }
        validate(s);
        for(int pass=0;pass<2;pass++){
            if(pass){need1(s.reduce(10),"rejected distinct noncyclic H");validate(s);}
            if(!s.nr)continue;
            for(int mode=0;mode<3;mode++){
                int outcome=tab.check(s,48+gen()%150,round%5,mode%2,10,mode);
                need1(!outcome,"false weighted certificate");checks++;
            }
        }
    }
    int words=0,kept=0;
    for(int k=1;k<=9;k++)for(int bits=0;bits<(1<<k);bits++){
        Torus::Image t;
        for(int i=0;i<k;i++){t.add_v();t.add_x((bits>>i&1)?-1:1);}
        bool equal=bits==0||bits+1==(1<<k);
        bool exception=(k>=7&&equal)||(k==8&&(bits==85||bits==170));
        need1(t.reject()==!exception,"short quotient classification");
        kept+=exception;words++;
    }
    cout<<"Heisenberg states=1200 max_word="<<maxlength<<" weighted_checks="<<checks<<" false_rejections=0"<<endl;
    cout<<"Torus words="<<words<<" excluded_by_test="<<words-kept<<" exceptions="<<kept<<endl;
    cout<<"CONTROLS OK"<<endl;
}
