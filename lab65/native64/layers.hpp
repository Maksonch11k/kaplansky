#pragma once
#include "kap_engine.hpp"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace kap {
// In the group <x,y | x y x^-1 = y^-1>, y^a x^b is uniquely
// determined by (a,b) provided y has infinite order. This remains
// true in every torsion-free realization with y != 1. See LAYERS_RU.
struct Layers {
    struct Point {
        int a,b;
        Point mul(Point h,bool flip)const{return {a+(flip&&b%2?-h.a:h.a),b+h.b};}
        bool operator==(Point h)const{return a==h.a&&b==h.b;}
        bool operator<(Point h)const{return b==h.b?a<h.a:b<h.b;}
    };
    struct Chart {
        int x=0,y=0;
        bool flip=false;
        int sx=0,sy=0;
        bool exact()const{return flip||sy!=0;}
        bool decode(Word w,Point& h)const{
            h={0,0};
            for(int t:w){
                const int d=t>0?1:-1;
                if(std::abs(t)==y)h.a+=d*(sy?sy:(flip&&h.b%2?-1:1));
                else if(std::abs(t)==x){
                    if(sy)h.a+=d*sx;
                    else h.b+=d;
                }else return false;
            }
            return true;
        }
        // A cyclic word on two signed letters. If every X is
        // followed by Y, substitute X -> X Y^-1 and cancel. A
        // singleton after these reversible moves proves cyclicity.
        bool primitive(Word w){
            if(w.n<3||w.n>48)return false;
            int u=w[0],v=0,n=w.n,nu=0;
            uint8_t t[48];
            for(int i=0;i<n;++i){
                if(w[i]==u){++nu;t[i]=0;continue;}
                if(!v)v=w[i];
                if(w[i]!=v||std::abs(v)==std::abs(u))return false;
                t[i]=1;
            }
            if(!v)return false;
            int count[2]={nu,n-nu};
            while(count[0]>1&&count[1]>1){
                int j=count[0]>count[1],out=0;
                for(int i=0;i<n;++i){
                    bool after=t[i?i-1:n-1]==j;
                    if(after&&t[i]==j)return false;
                }
                // Rotate to a minority letter, so no deletion wraps.
                int start=0;
                while(t[start]!=j)++start;
                std::rotate(t,t+start,t+n);
                for(int i=0;i<n;++i){
                    t[out++]=t[i];
                    if(t[i]==j)++i;
                }
                n=out;count[1-j]-=count[j];
            }
            if(count[0]!=1&&count[1]!=1)return false;
            // Each move preserved gcd. The original signed exponents
            // give the two powers of a common infinite-order element.
            x=std::abs(u);y=std::abs(v);flip=false;
            sx=(v>0?1:-1)*(w.n-nu);sy=(u>0?-1:1)*nu;
            return true;
        }
        bool parse(Word w){
            Collect rule;
            if(!rule.parse(w))return primitive(w);
            x=rule.x;y=rule.y;flip=rule.invert;sx=sy=0;
            return true;
        }
    };
    int checks=0,blocked=0,collisions=0,oddProofs=0,powers=0;
    struct Entry {Point value;int cell;};
    std::vector<Entry> products;
    std::vector<int> equiv;
    bool extra=false;
    const int *overlay()const{return extra?equiv.data():nullptr;}
    static int inside(int u,int v,int p,int q,int r,int s){
        return u*q+v*p+u*v+(r-u)*(s-v);
    }
    static int capacity(int p,int q,int r,int s){
        // u and v are the numbers of further rows and columns in H.
        // Each support must also have at least one member outside H.
        return std::max({inside(0,0,p,q,r,s),inside(r-1,0,p,q,r,s),
                         inside(0,s-1,p,q,r,s),inside(r-1,s-1,p,q,r,s)});
    }
    bool check(int n,int m,const Engine::Basis &base,const Chart &rule){
        const bool independent=rule.exact();
        if(rule.sy)++powers;
        ++checks;
        if(independent)for(size_t i=n+base.k;i<base.words.size();++i){
            Point rel{};
            if(rule.decode(base.words[i],rel)&&(rel.a||rel.b))return true;
        }
        Point a[128],b[512];
        int p=0,q=0,rows[128],cols[512];
        for(int i=0;i<n;++i)if(rule.decode(base.words[i],a[p]))rows[p++]=i;
        for(int i=0;i<base.k;++i)if(rule.decode(base.words[n+i],b[q]))cols[q++]=i;
        if(independent&&(p==n||q==m))return true;
        products.clear();
        for(int i=0;i<p;i++)for(int j=0;j<q;j++)
            products.push_back({a[i].mul(b[j],rule.flip),rows[i]+n*cols[j]});
        std::sort(products.begin(),products.end(),[](const Entry &u,const Entry &v){
            return u.value<v.value;
        });
        int odd=0;
        if(!extra)equiv.assign(n*base.k,-1);
        for(int i=0;i<p*q;){
            int j=i+1,c=products[i].cell;
            while(j<p*q&&products[i].value==products[j].value){
                int d=products[j].cell;
                if(c%n==d%n||c/n==d/n){++collisions;return true;}
                equiv[d]=c;extra=true;++j;
            }
            odd+=(j-i)&1;
            i=j;
        }
        if(!independent||odd<=capacity(p,q,n-p,m-q))return false;
        ++oddProofs;
        return true;
    }
    bool reject(const Engine::Basis &base,int n,int m){
        if(!base.r||base.n!=n||base.k>m||base.r<2||n>128||m>512)return false;
        Chart rule;int remaining=8;
        for(size_t j=n+base.k;j<base.words.size();++j){
            if(!rule.parse(base.words[j]))continue;
            if(check(n,m,base,rule)){++blocked;return true;}
            if(!--remaining)break;
        }
        return false;
    }
};
}
